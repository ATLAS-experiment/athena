/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "src/TrackParamsEstimationTool.h"
#include "xAODInDetMeasurement/SpacePoint.h"
#include "ActsGeometry/ATLASMagneticFieldWrapper.h"
#include "Acts/Seeding/EstimateTrackParamsFromSeed.hpp"
#include "Acts/SpacePointFormation/StripSpacePointCalibration.hpp"
#include "Acts/EventData/StripSpacePointCalibrationDetails.hpp"
#include "Acts/EventData/TransformationHelpers.hpp"
#include "Acts/Utilities/MathHelpers.hpp"
#include "Acts/Utilities/Result.hpp"
#include "Acts/Utilities/VectorHelpers.hpp"

#include <cstddef>
#include <algorithm>
#include <cmath>
#include <ranges>
#include <span>
#include <vector>

namespace ActsTrk {

namespace {

bool isStripSpacePoint(const xAOD::SpacePoint* sp) {
  return sp->elementIdList().size() > 1;
}

// Move the strip space points along their strips, so that they match the track
// tangents at their positions. The pixel space points do not change.
void calibrateStripSpacePoints(
    std::span<const xAOD::SpacePoint* const> spacePoints,
    std::span<Acts::Vector3> spPositions,
    std::span<const Acts::Vector3> spTangents) {
  for (std::size_t j = 0; j < spacePoints.size(); ++j) {
    const xAOD::SpacePoint* sp = spacePoints[j];
    if (!isStripSpacePoint(sp)) {
      continue;
    }

    Acts::OuterStripSpacePointCalibrationDetails calibrationDetails;
    Eigen::Map<Eigen::Vector3f>(calibrationDetails.outerCenter.data()) = sp->topStripCenter();
    Eigen::Map<Eigen::Vector3f>(calibrationDetails.innerToOuterSeparation.data()) = sp->stripCenterDistance();
    Eigen::Map<Eigen::Vector3f>(calibrationDetails.outerHalfVector.data()) = sp->topHalfStripLength() * sp->topStripDirection();
    Eigen::Map<Eigen::Vector3f>(calibrationDetails.innerHalfVector.data()) = sp->bottomHalfStripLength() * sp->bottomStripDirection();
    const Acts::OuterStripSpacePointCalibrationDetailsDerived derivedCalibrationDetails =
      Acts::deriveOuterStripSpacePointCalibrationDetails(calibrationDetails);

    const std::optional<Eigen::Vector3f> calibratedPosition =
      Acts::calibrateOuterStripSpacePoint(spTangents[j].cast<float>(), derivedCalibrationDetails);
    if (!calibratedPosition.has_value()) {
      continue;
    }
    spPositions[j] = calibratedPosition->cast<double>();
  }
}

template <typename sp_range_t>
Acts::FreeVector estimateTrackParamsFromSeed(
    const sp_range_t& spRange,
    const Acts::Vector3& bField,
    const std::size_t stripCalibrationIterations) {
  std::array<const xAOD::SpacePoint*, 3> spArray{};
  std::array<Acts::Vector3, 3> spPositions{};

  std::size_t i = 0;
  for (const auto* sp : spRange) {
    if (sp == nullptr) {
      throw std::invalid_argument("Empty space point found.");
    }
    if (i >= spArray.size()) {
      throw std::invalid_argument("More than 3 space points provided.");
    }
    spArray[i] = sp;
    spPositions[i] = Acts::Vector3(sp->x(), sp->y(), sp->z());
    ++i;
  }
  if (i < spArray.size()) {
    throw std::invalid_argument("Less than 3 space points provided.");
  }

  if (std::ranges::any_of(spArray, isStripSpacePoint)) {
    std::array<Acts::Vector3, 3> spTangents{};

    for (std::size_t i = 0; i < stripCalibrationIterations; ++i) {
      Acts::estimateTrackParamsFromSeed(
        spPositions[0], 0, spPositions[1], spPositions[2], bField,
        &spTangents[0], &spTangents[1], &spTangents[2]);

      calibrateStripSpacePoints(spArray, spPositions, spTangents);
    }
  }

  return Acts::estimateTrackParamsFromSeed(
    spPositions[0], 0, spPositions[1], spPositions[2], bField);
}

// Free track parameters fitted to the seed by the GBTS tracking filter, if
// the seed carries a usable fit. Split seeds and seeds of other seeders
// carry no fit, and a zero q/p would give NaN in the covariance transport.
std::optional<Acts::FreeVector> seedGbtsFreeParams(const ActsTrk::Seed& seed) {
  const std::optional<Acts::FreeVector> freeParams = seed.freeParameters();
  if (freeParams && (*freeParams)[Acts::eFreeQOverP] == 0.0) {
    return std::nullopt;
  }
  return freeParams;
}

// Fit a helix through all space points of the range. The fit of three space
// points is exact, so the triplet estimate is used for them.
template <typename sp_range_t>
Acts::Result<Acts::FreeVector> estimateTrackParamsFromAllSpacePoints(
    const sp_range_t& spRange,
    const Acts::Vector3& bField,
    const std::size_t stripCalibrationIterations,
    const std::size_t geometricRefineIterations,
    const double weightExponent) {
  std::vector<const xAOD::SpacePoint*> spacePoints;
  std::vector<Acts::Vector3> spPositions;
  for (const auto* sp : spRange) {
    if (sp == nullptr) {
      throw std::invalid_argument("Empty space point found.");
    }
    spacePoints.push_back(sp);
    spPositions.emplace_back(sp->x(), sp->y(), sp->z());
  }

  if (spacePoints.size() == 3) {
    return Acts::Result<Acts::FreeVector>::success(
      estimateTrackParamsFromSeed(spacePoints, bField, stripCalibrationIterations));
  }

  // An empty span gives uniform weights
  std::vector<double> weights;
  if (weightExponent != 0) {
    weights.reserve(spPositions.size());
    for (const Acts::Vector3& position : spPositions) {
      const double r = Acts::VectorHelpers::perp(position);
      weights.push_back(r > 0 ? std::pow(r, -weightExponent) : 1.);
    }
  }

  const auto fit = [&](std::size_t referenceIndex) {
    return Acts::estimateTrackParamsFromSpacePoints(
      spPositions, bField, 0, geometricRefineIterations, weights, referenceIndex);
  };

  if (std::ranges::any_of(spacePoints, isStripSpacePoint)) {
    std::vector<Acts::Vector3> spTangents(spacePoints.size(), Acts::Vector3::Zero());

    for (std::size_t i = 0; i < stripCalibrationIterations; ++i) {
      // The fitted helix does not depend on the reference index, so the
      // direction at the reference is the tangent at that space point
      for (std::size_t j = 0; j < spacePoints.size(); ++j) {
        if (!isStripSpacePoint(spacePoints[j])) {
          continue;
        }
        const Acts::Result<Acts::FreeVector> tangentParams = fit(j);
        if (!tangentParams.ok()) {
          return Acts::Result<Acts::FreeVector>::failure(tangentParams.error());
        }
        spTangents[j] = tangentParams->segment<3>(Acts::eFreeDir0);
      }

      calibrateStripSpacePoints(spacePoints, spPositions, spTangents);
    }
  }

  return fit(0);
}

}

  TrackParamsEstimationTool::TrackParamsEstimationTool(const std::string& type,
						       const std::string& name,
						       const IInterface* parent)
    : base_class(type, name, parent)  
  {}

  StatusCode TrackParamsEstimationTool::initialize() 
  {
    ATH_MSG_INFO( "Initializing " << name() << "..." );

    ATH_MSG_DEBUG( "Properties Summary:" );
    ATH_MSG_DEBUG( "   " << m_sigmaLoc0 );
    ATH_MSG_DEBUG( "   " << m_sigmaLoc1 );
    ATH_MSG_DEBUG( "   " << m_sigmaPhi );
    ATH_MSG_DEBUG( "   " << m_sigmaTheta );
    ATH_MSG_DEBUG( "   " << m_sigmaQOverP );
    ATH_MSG_DEBUG( "   " << m_sigmaT0 );
    ATH_MSG_DEBUG( "   " << m_initialVarInflation );
    ATH_MSG_DEBUG( "   " << m_bFieldMode );
    ATH_MSG_DEBUG( "   " << m_firstSp );
    ATH_MSG_DEBUG( "   " << m_minDeltaR );
    ATH_MSG_DEBUG( "   " << m_stripCalibrationIterations );
    ATH_MSG_DEBUG( "   " << m_geometricRefineIterations );
    ATH_MSG_DEBUG( "   " << m_spacePointWeightExponent );
    ATH_MSG_DEBUG( "   " << m_refitSeeds );
    ATH_MSG_DEBUG( "   " << m_useGbtsSeedParams );

    if (m_bFieldMode < 0 || m_bFieldMode > 2) {
      ATH_MSG_FATAL("bFieldMode must be 0, 1 or 2, but is " << m_bFieldMode.value());
      return StatusCode::FAILURE;
    }

    ATH_CHECK(m_fitterTool.retrieve(EnableTool{m_refitSeeds}));

    m_logger = makeActsAthenaLogger(this, "Acts");

    m_extrapolator = Extrapolator(Stepper(std::make_shared<ATLASMagneticFieldWrapper>()), Navigator(), logger().cloneWithSuffix("Prop"));

    m_spacePointIndicesFun = spacePointIndicesFun();

    if (m_refitSeeds) {
      ATH_CHECK(m_trackingGeometrySvc.retrieve());
      m_uncalibMeasSurfAcc = detail::xAODUncalibMeasSurfAcc {m_trackingGeometrySvc.get()};
    }

    return StatusCode::SUCCESS;
  }

  std::pair<std::optional<Acts::BoundTrackParameters>, TrackParamsEstimationTool::EstimationStatus>
  TrackParamsEstimationTool::estimateTrackParameters(
						     const ActsTrk::Seed& seed,
						     std::size_t spIndex,
						     const Acts::GeometryContext& geoContext,
						     const Acts::MagneticFieldContext& magFieldContext,
						     const Acts::CalibrationContext& calContext,
						     RetrieveSurfaceFun_t retrieveSurface) const
  {
    const auto& sp_collection = seed.sp();
    if ( sp_collection.size() < 3 || spIndex >= sp_collection.size() ) return {std::nullopt, kNoSeedRefit};
    const xAOD::SpacePoint* field_sp = m_bFieldMode == 2 ? sp_collection.front()
                                         : sp_collection.at(m_spacePointIndicesFun(sp_collection, spIndex)[0]);

    // Magnetic Field
    ATLASMagneticFieldWrapper magneticField;
    Acts::MagneticFieldProvider::Cache magFieldCache = magneticField.makeCache( magFieldContext );
    Acts::Vector3 bField = *magneticField.getField( Acts::Vector3(field_sp->x(), field_sp->y(), field_sp->z()),
                                                    magFieldCache );
    if (m_bFieldMode == 1) {
        bField[0] = 0.0;
        bField[1] = 0.0;
    }

    // Get the surface of the estimate. The refit starts from the first SP.
    const std::size_t estimateSp = m_refitSeeds ? 0 : spIndex;
    const xAOD::SpacePoint& surface_sp = *sp_collection.at(estimateSp);
    const Acts::Surface& surface = retrieveSurface(surface_sp, measurementIndex(surface_sp, estimateSp));

    return estimateTrackParameters(
				   seed,
				   spIndex,
				   geoContext,
				   magFieldContext,
				   calContext,
				   surface,
				   bField);
  }

  std::pair<std::optional<Acts::BoundTrackParameters>, TrackParamsEstimationTool::EstimationStatus>
  TrackParamsEstimationTool::estimateTrackParameters(
						     const ActsTrk::Seed& seed,
						     std::size_t spIndex,
						     const Acts::GeometryContext& geoContext,
						     const Acts::MagneticFieldContext& magFieldContext,
						     const Acts::CalibrationContext& calContext,
						     const Acts::Surface& surface,
						     const Acts::Vector3& bField) const
  {
    return estimateTrackParameters(
				   m_useGbtsSeedParams,
				   seed,
				   spIndex,
				   geoContext,
				   magFieldContext,
				   calContext,
				   surface,
				   bField);
  }

  std::pair<std::optional<Acts::BoundTrackParameters>, TrackParamsEstimationTool::EstimationStatus>
  TrackParamsEstimationTool::estimateTrackParameters(
						     bool useGbtsSeedParams,
						     const ActsTrk::Seed& seed,
						     std::size_t spIndex,
						     const Acts::GeometryContext& geoContext,
						     const Acts::MagneticFieldContext& magFieldContext,
						     const Acts::CalibrationContext& calContext,
						     const Acts::Surface& surface,
						     const Acts::Vector3& bField) const
  {
    // Get SPs
    const auto& sp_collection = seed.sp();
    const std::size_t nSp = sp_collection.size();
    if (nSp < 3 || spIndex >= nSp) return {std::nullopt, kNoSeedRefit};
    const bool reverse = reverseOrder(nSp, spIndex);

    // Map a position in the order of the estimate to the seed index, and a seed index to the SP
    const auto in_order = std::views::transform([reverse, nSp](std::size_t i) { return reverse ? nSp - 1 - i : i; });
    const auto sp_collection_extract = std::views::transform([&sp_collection](std::size_t i) {
      return sp_collection.at(i);
    });

    // Compute free parameters
    Acts::FreeVector freeParams;
    bool freeParamsFromGbtsFit = false;
    if (const std::optional<Acts::FreeVector> gbtsFreeParams = useGbtsSeedParams ? seedGbtsFreeParams(seed) : std::nullopt) {
      // The GBTS tracking filter already fit a helix to the seed while seeding; use that instead of refitting the space points
      freeParams = *gbtsFreeParams;
      freeParamsFromGbtsFit = true;
    } else if (m_parameterEstimationMode == 4) {
      const Acts::Result<Acts::FreeVector> freeParamsResult = estimateTrackParamsFromAllSpacePoints(
        std::views::iota(std::size_t{0}, nSp) | in_order | sp_collection_extract, bField, m_stripCalibrationIterations,
        m_geometricRefineIterations, m_spacePointWeightExponent);
      if (!freeParamsResult.ok()) {
        ATH_MSG_DEBUG("Fit of " << nSp << "-SP seed failed - " << freeParamsResult.error().message());
        return {std::nullopt, kNoSeedRefit};
      }
      freeParams = *freeParamsResult;
    } else {
      freeParams = estimateTrackParamsFromSeed(m_spacePointIndicesFun(sp_collection, spIndex) | sp_collection_extract, bField, m_stripCalibrationIterations);
    }

    // The fit cannot resolve the curvature of a straight seed, and a zero
    // q/p gives NaN in the covariance transport
    if (freeParams[Acts::eFreeQOverP] == 0) {
       ATH_MSG_DEBUG("Fit of " << nSp << "-SP seed did not resolve the curvature - skip seed");
       return {std::nullopt, kNoSeedRefit};
    }

    if (!freeParamsFromGbtsFit && m_parameterEstimationMode == 1 && nSp > 3ul) {
      const auto spacePointIndicesFun2 = [](std::size_t nSp) -> std::array<std::size_t, 3> {
        return {0, nSp / 2ul, nSp - 1};
      };
      const Acts::FreeVector freeParams2 = estimateTrackParamsFromSeed(spacePointIndicesFun2(nSp) | in_order | sp_collection_extract, bField, m_stripCalibrationIterations);
      ATH_MSG_DEBUG("update seed p = " << 1.0 / freeParams[Acts::eFreeQOverP] << " to " << 1.0 / freeParams2[Acts::eFreeQOverP]);
      freeParams[Acts::eFreeQOverP] = freeParams2[Acts::eFreeQOverP];
    }

    if (reverse) {
      // the reverse estimate points inward; flip it outward
      freeParams = Acts::reflectFreeParameters(freeParams);
    }

    // Convert free params to curvilinear params for extrapolation
    Acts::BoundTrackParameters curvilinearParams = Acts::BoundTrackParameters::createCurvilinear(
      freeParams.segment<4>(Acts::eFreePos0),
      freeParams.segment<3>(Acts::eFreeDir0),
      freeParams[Acts::eFreeQOverP],
      std::nullopt,
      Acts::ParticleHypothesis::pion());

    // Extrapolate to surface
    Acts::PropagatorPlainOptions propOptions(geoContext, magFieldContext);
    propOptions.direction = Acts::Direction::fromScalarZeroAsPositive(
        surface.intersect(
          geoContext,
          freeParams.segment<3>(Acts::eFreePos0),
          freeParams.segment<3>(Acts::eFreeDir0)
        ).closest().pathLength());

    std::optional<Acts::BoundTrackParameters> boundParams;
    auto boundParamsResult =
        m_extrapolator->propagateToSurface(curvilinearParams, surface, propOptions);

    if (!boundParamsResult.ok()) {
      ATH_MSG_DEBUG("Extrapolation from " << seed.sp().size() << "-SP seed at SP " << spIndex << " failed - "
                    << (freeParamsFromGbtsFit    ? "use the fit of the space points" :
                        m_allowPropagatorFailure ? "use curvilinear parameters" :
                                                   "skip seed"));
      if (freeParamsFromGbtsFit) {
        // The GBTS fit does not reach the surface, give way to the estimate from the space points and try again
        // using a recursive call with useGbtsSeedParams=false (so can only recurse one time).
        return estimateTrackParameters(
                                       false,
                                       seed,
                                       spIndex,
                                       geoContext,
                                       magFieldContext,
                                       calContext,
                                       surface,
                                       bField);
      } else if (m_allowPropagatorFailure) {
        // Fallback: use curvilinear parameters instead of failing
        boundParams = curvilinearParams;
      } else {
        return {std::nullopt, kNoSeedRefit};
      }
    } else {
      boundParams = *boundParamsResult;
    }

    // Estimate covariance
    Acts::EstimateTrackParamCovarianceConfig covarianceEstimationConfig = {
      .initialSigmas = {m_sigmaLoc0, m_sigmaLoc1, m_sigmaPhi, m_sigmaTheta, m_sigmaQOverP, m_sigmaT0},
      .initialSigmaPtRel = m_initialSigmaPtRel,
      .initialVarInflation = Eigen::Map<const Acts::BoundVector>(m_initialVarInflation.value().data()),
      .noTimeVarInflation = 1.0,
    };
    boundParams->covariance() = Acts::estimateTrackParamCovariance(
      covarianceEstimationConfig,
      boundParams->parameters(),
      false);

    if (!m_refitSeeds) {
      ATH_MSG_DEBUG("estimateTrackParams from " << seed.sp().size() << "-SP seed at SP " << spIndex << " succeeded"
                    << (freeParamsFromGbtsFit ? " (GBTS filter fit)" : ""));
      return {boundParams,
              freeParamsFromGbtsFit ? kGbtsSeedParams : kNoSeedRefit};
    }

    auto refitResult = doRefit(seed, *boundParams, geoContext, magFieldContext, calContext, spIndex);
    ATH_MSG_DEBUG("Refit " << seed.sp().size() << "-SP seed at SP " << spIndex << " " << (refitResult ? "succeeded" : "failed"));
    if (refitResult) {
      // The covariance of the refit is too small as an input to the CKF,
      // so use the same crude estimate as for the unfitted seed
      refitResult->covariance() = Acts::estimateTrackParamCovariance(
        covarianceEstimationConfig,
        refitResult->parameters(),
        false);
      return {refitResult, kSeedRefitSuccess};
    } else {
      return {boundParams, kSeedRefitFailed};
    }

  }

  // Selects the 3 SPs of a seed for the estimate, in the order of the estimate
  ITrackParamsEstimationTool::SpacePointIndicesFun_t TrackParamsEstimationTool::spacePointIndicesFun() const {
    // rule(nSp, sp) picks positions in estimate order; inOrder maps them to seed indices
    const auto inOrder = [this](auto rule) -> SpacePointIndicesFun_t {
      return [this, rule](const ActsTrk::SpacePointRange& spacePoints, std::size_t spIndex) -> std::array<std::size_t, 3> {
        const std::size_t nSp = spacePoints.size();
        const bool reverse = reverseOrder(nSp, spIndex);
        const auto at = [reverse, nSp](std::size_t i) { return reverse ? nSp - 1 - i : i; };
        std::array<std::size_t, 3> indices = rule(nSp, [&](std::size_t i) { return spacePoints[at(i)]; });
        for (std::size_t& i : indices) i = at(i);
        return indices;
      };
    };
    // MinDeltaR
    if (m_parameterEstimationMode == 3) {
      const double minDeltaR = m_minDeltaR;
      return inOrder([minDeltaR](std::size_t nSp, auto spAt) -> std::array<std::size_t, 3> {
        std::array<std::size_t, 3> indices{};
        std::size_t nSelected = 0;
        double lastDistance = 0.;
        for (std::size_t i = 0; i < nSp && nSelected < indices.size(); ++i) {
          const xAOD::SpacePoint* sp = spAt(i);
          const double distance = Acts::fastHypot(sp->x(), sp->y(), sp->z());
          if (nSelected > 0 && std::abs(distance - lastDistance) <= minDeltaR) {
            continue;
          }
          indices[nSelected++] = i;
          lastDistance = distance;
        }
        if (nSelected < indices.size()) {
          if (nSp > 3ul)
            return {0, nSp / 2ul, nSp - 1};
          else
            return {0, 1, 2};
        }
        return indices;
      });
    }
    // FirstMiddleLast. The fit of all SPs uses the same SPs to detect duplicate seeds.
    if (m_parameterEstimationMode == 2 || m_parameterEstimationMode == 4) {
      return inOrder([](std::size_t nSp, auto) -> std::array<std::size_t, 3> {
        if (nSp > 3ul)
          return {0, nSp / 2ul, nSp - 1};
        else
          return {0, 1, 2};
      });
    } else if (m_firstSp > 0ul) {
      std::size_t firstSp = m_firstSp;
      return inOrder([firstSp](std::size_t nSp, auto) -> std::array<std::size_t, 3> {
        if (nSp > 3ul) {
          std::size_t first = std::min(firstSp, nSp - 3ul);
          return {first, first + 1, first + 2};
        } else
          return {0, 1, 2};
      });
    } else {
      return inOrder([](std::size_t, auto) -> std::array<std::size_t, 3> {
        return {0, 1, 2};
      });
    }
  };


  // Refit track. Used if refitSeeds=True.
  std::optional<Acts::BoundTrackParameters> TrackParamsEstimationTool::doRefit(
      const ActsTrk::Seed &measurement,
      const Acts::BoundTrackParameters &initialParameters,
      const Acts::GeometryContext& geometry,
      const Acts::MagneticFieldContext& magField,
      const Acts::CalibrationContext& calib,
      std::size_t spIndex) const {
    // Perform KF before CKF. The target is the measurement where the search starts.
    const xAOD::SpacePoint& sp = *measurement.sp().at(spIndex);
    const Acts::Surface* targetSurface = m_uncalibMeasSurfAcc.get(sp.measurements().at(measurementIndex(sp, spIndex)));
    if (not targetSurface) {
      ATH_MSG_WARNING("Could not identify the target surface for fitting the provided seed");
      return std::nullopt;
    }
    const auto fittedSeedCollection = m_fitterTool->fit(measurement, initialParameters,
                                                        geometry, magField, calib,
                                                        *targetSurface);
    if (not fittedSeedCollection) {
      ATH_MSG_VERBOSE("KF fit failure");
      return std::nullopt;
    }
    if (fittedSeedCollection->size() != 1) {
      ATH_MSG_WARNING("KF produced " << fittedSeedCollection->size() << " tracks but should produce 1!");
      return std::nullopt;
    }
    const auto fittedSeed = fittedSeedCollection->getTrack(0);

    // get the track state on the target surface
    std::optional<typename decltype(fittedSeed)::ConstTrackStateProxy> trackState {std::nullopt};
    if (spIndex == 0) {
      trackState = fittedSeed.innermostTrackState();
    }
    if (!trackState) {
      // also for a track that is not forward linked (fixed by #5666)
      for (auto st : fittedSeed.trackStatesReversed()) {
        if (&st.referenceSurface() == targetSurface) {
          trackState = st;
          break;
        }
      }
    }

    if (!trackState) {
      ATH_MSG_VERBOSE("Missing track state on the target surface");
      return std::nullopt;
    }

    // Return updated parameters
    return fittedSeed.createParametersFromState(trackState.value());
  };

}
// namespace ActsTrk
