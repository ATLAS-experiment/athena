/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#include "EgammaExtrapolationTools.h"

#include "ActsEvent/Decoration.h"
#include "ActsGeometry/ATLASMagneticFieldWrapper.h"
#include "ActsGeometryInterfaces/GeometryDefs.h"
#include "ActsInterop/Logger.h"
#include "ActsInterop/UnitConverters.h"
#include "FourMomUtils/P4Helpers.h"
#include "xAODCaloEvent/CaloCluster.h"
#include "xAODTracking/TrackParticle.h"

#include "Acts/Definitions/Units.hpp"
#include "Acts/Geometry/TrackingGeometry.hpp"
#include "Acts/Surfaces/BoundaryTolerance.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace {
  /// Calorimeter volumes of the ACTS tracking geometry (CaloBlueprintNodeBuilder)
  bool isCaloVolume(const Acts::GeometryIdentifier::Value volume) {
    using namespace ActsTrk::detail::GeoVolIds;
    return volume == s_caloEnvelopeID || volume == s_caloBarrelId ||
           volume == s_caloEndcapAId || volume == s_caloEndcapCId;
  }

  /// Index 0-3 of a sampling, as in EMExtrapolationTools::getMatchAtCalo
  int emLayerIndex(const CaloSampling::CaloSample sampling) {
    switch (sampling) {
      case CaloSampling::PreSamplerB:
      case CaloSampling::PreSamplerE:
        return 0;
      case CaloSampling::EMB1:
      case CaloSampling::EME1:
        return 1;
      case CaloSampling::EMB2:
      case CaloSampling::EME2:
      case CaloSampling::FCAL0:
        return 2;
      case CaloSampling::EMB3:
      case CaloSampling::EME3:
        return 3;
      default:
        return -1;
    }
  }

  /// Samplings the track is compared with (EgammaExtrapolationTools::clusterSamplings)
  constexpr std::array s_emSamplings{
    CaloSampling::PreSamplerB, CaloSampling::EMB1, CaloSampling::EMB2, CaloSampling::EMB3,
    CaloSampling::PreSamplerE, CaloSampling::EME1, CaloSampling::EME2, CaloSampling::EME3,
    CaloSampling::FCAL0};
}

namespace ActsTrk {


EgammaExtrapolationTools::~EgammaExtrapolationTools() = default;

StatusCode
EgammaExtrapolationTools::initialize()
{
  ATH_CHECK(m_trackingGeometrySvc.retrieve());
  ATH_CHECK(m_ctxProvider.initialize());

  m_logger = makeActsAthenaLogger(this, name());
  m_propagator.emplace(Acts::SympyStepper(std::make_shared<ATLASMagneticFieldWrapper>()),
                       Acts::VoidNavigator(), logger().cloneWithSuffix("Prop"));

  // The calorimeter samplings are identified in the ACTS tracking geometry by the surface
  // identifiers: calorimeter volume, layer = CaloSampling::CaloSample (CaloBlueprintNodeBuilder).
  // A barrel sampling is one cylinder, an endcap sampling one disc per side (endcap volume A or C).
  bool duplicates = false;
  m_trackingGeometrySvc->trackingGeometry()->apply([&](const Acts::Surface& surface) {
    const Acts::GeometryIdentifier& id = surface.geometryId();
    if (id.sensitive() == 0 || !isCaloVolume(id.volume())) {
      return;
    }
    const auto sampling = static_cast<CaloSampling::CaloSample>(id.layer());
    if (std::ranges::find(s_emSamplings, sampling) == s_emSamplings.end()) {
      return;
    }
    SamplingSurfaces& surfaces = m_samplingSurfaces[sampling];
    const bool negativeSide = id.volume() != detail::GeoVolIds::s_caloEndcapAId;
    const bool positiveSide = id.volume() != detail::GeoVolIds::s_caloEndcapCId;
    if ((negativeSide && surfaces.negative) || (positiveSide && surfaces.positive)) {
      ATH_MSG_ERROR("More than one surface for calorimeter sampling "
                    << CaloSampling::getSamplingName(sampling) << " in the tracking geometry: "
                    << id);
      duplicates = true;
      return;
    }
    if (negativeSide) {
      surfaces.negative = surface.getSharedPtr();
    }
    if (positiveSide) {
      surfaces.positive = surface.getSharedPtr();
    }
  });
  if (duplicates) {
    return StatusCode::FAILURE;
  }

  std::stringstream found;
  for (const auto& [sampling, surfaces] : m_samplingSurfaces) {
    found << CaloSampling::getSamplingName(sampling) << " ";
  }
  ATH_MSG_DEBUG("Calorimeter sampling surfaces in the tracking geometry: " << found.str());
  // The match is decided in the second sampling: these surfaces must be there.
  for (const CaloSampling::CaloSample sampling :
       {CaloSampling::EMB2, CaloSampling::EME2, CaloSampling::FCAL0}) {
    const auto it = m_samplingSurfaces.find(sampling);
    if (it == m_samplingSurfaces.end() || !it->second.negative || !it->second.positive) {
      ATH_MSG_ERROR("Calorimeter sampling " << CaloSampling::getSamplingName(sampling)
                    << " not found on both sides in the tracking geometry. Found: " << found.str());
      return StatusCode::FAILURE;
    }
  }
  for (const CaloSampling::CaloSample sampling : s_emSamplings) {
    if (!m_samplingSurfaces.contains(sampling)) {
      ATH_MSG_WARNING("Calorimeter sampling " << CaloSampling::getSamplingName(sampling)
                      << " not in the tracking geometry: tracks are not compared with clusters in it");
    }
  }
  return StatusCode::SUCCESS;
}

std::vector<CaloSampling::CaloSample>
EgammaExtrapolationTools::clusterSamplings(const xAOD::CaloCluster& cluster)
{
  // Figure which samplings we need based on where most of the energy of the cluster is:
  // EM barrel, EM endcap or forward calorimeter (as EMExtrapolationTools).
  constexpr std::array barrelLayers{
    CaloSampling::PreSamplerB, CaloSampling::EMB1, CaloSampling::EMB2, CaloSampling::EMB3};
  constexpr std::array endcapLayers{
    CaloSampling::PreSamplerE, CaloSampling::EME1, CaloSampling::EME2, CaloSampling::EME3};
  constexpr std::array endcapLayersAboveEta2p5{CaloSampling::EME2, CaloSampling::EME3};
  constexpr std::array forwardLayers{CaloSampling::FCAL0};

  std::vector<CaloSampling::CaloSample> clusterLayers;
  clusterLayers.reserve(4);
  auto addLayers = [&](const auto& srcLayers) {
    std::ranges::copy_if(srcLayers, std::back_inserter(clusterLayers),
                         [&](const CaloSampling::CaloSample sampling) { return cluster.hasSampling(sampling); });
  };

  if (cluster.inBarrel() && (!cluster.inEndcap() ||
                             cluster.eSample(CaloSampling::EMB2) >= cluster.eSample(CaloSampling::EME2))) {
    addLayers(barrelLayers);
  } else if (cluster.eSample(CaloSampling::EME2) > cluster.eSample(CaloSampling::FCAL0)) {
    if (std::abs(cluster.eta()) < 2.5) {
      addLayers(endcapLayers);
    } else {
      addLayers(endcapLayersAboveEta2p5);
    }
  } else {
    addLayers(forwardLayers);
  }
  return clusterLayers;
}

std::optional<Acts::BoundTrackParameters>
EgammaExtrapolationTools::perigeeParameters(const xAOD::TrackParticle& track)
{
  const std::optional<TrackContainer::ConstTrackProxy> actsTrack = getActsTrack(track);
  if (!actsTrack || !actsTrack->hasReferenceSurface()) {
    return std::nullopt;
  }
  return actsTrack->createParametersAtReference();
}

Acts::GeometryContext
EgammaExtrapolationTools::geometryContext(const EventContext& ctx) const
{
  return m_ctxProvider.getGeometryContext(ctx);
}

std::optional<Acts::BoundTrackParameters>
EgammaExtrapolationTools::startParameters(const Acts::GeometryContext& gctx,
                                          const xAOD::CaloCluster& cluster,
                                          const xAOD::TrackParticle& track,
                                          ExtrapolateFrom from) const
{
  switch (from) {
    case ExtrapolateFrom::Perigee:
      return perigeeParameters(track);

    case ExtrapolateFrom::PerigeeRescaled: {
      // perigee with the momentum rescaled to the cluster energy
      std::optional<Acts::BoundTrackParameters> perigee = perigeeParameters(track);
      if (perigee) {
        perigee->parameters()[Acts::eBoundQOverP] =
          perigee->charge() / energyToActs(cluster.e());
      }
      return perigee;
    }

    case ExtrapolateFrom::LastMeasurement: {
      std::optional<Acts::BoundTrackParameters> last = lastTrackParameters(track);
      if (!last) {
        ATH_MSG_WARNING("No last measurement on the ACTS track of the track particle (pt "
                        << track.pt() << ", eta " << track.eta() << "): not extrapolated from it");
        return std::nullopt;
      }
      // Calo entry around z EME1 3750  and r  EMB1 1550
      const Acts::Vector3 position = last->position(gctx);
      if (position.perp() > 1550. || std::abs(position.z()) > 3750.) {
        ATH_MSG_WARNING("Last measurement of the track beyond the calorimeter entrance (r "
                        << position.perp() << ", z " << position.z()
                        << "): not extrapolated from it");
        return std::nullopt;
      }
      return last;
    }
  }
  return std::nullopt;
}

std::optional<EgammaExtrapolationTools::CaloMatch>
EgammaExtrapolationTools::matchAtCalo(const EventContext& ctx,
                                      const xAOD::CaloCluster& cluster,
                                      const xAOD::TrackParticle& track,
                                      const std::vector<CaloSampling::CaloSample>& samplings,
                                      ExtrapolateFrom from) const
{
  if (cluster.e() < 10 && track.pt() < 10) { // This is 10 MeV
    ATH_MSG_WARNING("Cluster energy (" << cluster.e() << " MeV) and track pt (" << track.pt()
                    << " MeV) both below 10 MeV: track not extrapolated");
    return std::nullopt;
  }

  const Acts::GeometryContext gctx = m_ctxProvider.getGeometryContext(ctx);
  std::optional<Acts::BoundTrackParameters> current = startParameters(gctx, cluster, track, from);
  if (!current) {
    ATH_MSG_DEBUG("No start parameters for a track with : Track Pt " << track.pt()
                  << " Track Eta " << track.eta() << " Track Phi " << track.phi());
    return std::nullopt;
  }

  // The options keep references to the contexts: both must outlive the propagation.
  const Acts::MagneticFieldContext mctx = m_ctxProvider.getMagneticFieldContext(ctx);
  using Options = Propagator_t::Options<>;
  Options options(gctx, mctx);
  options.direction = Acts::Direction::Forward();

  // Negative tracks bend to the positive direction: flip the delta phi sign for positive ones.
  const bool flipSign = track.charge() > 0;
  CaloMatch matches{};
  std::size_t nFound = 0;
  // From one sampling to the next, starting from the last surface reached
  for (const CaloSampling::CaloSample sampling : samplings) {
    const int i = emLayerIndex(sampling);
    const auto it = m_samplingSurfaces.find(sampling);
    if (i < 0 || it == m_samplingSurfaces.end()) {
      continue;
    }
    const Acts::Surface& surface = cluster.eta() < 0. ? *it->second.negative : *it->second.positive;

    // The sampling surface is reached also outside its bounds
    // without boundary check. A propagation target is reached only within its bounds: the
    // navigator also gets the surface as an additional surface without bounds check.
    options.navigation.additionalSurfaces.clear();
    options.navigation.registerAdditionalSurface(surface, Acts::BoundaryTolerance::Infinite());
    auto result = m_propagator->propagate(*current, surface, options);
    if (!result.ok() || !result->endParameters) {
      ATH_MSG_DEBUG("Extrapolation to " << CaloSampling::getSamplingName(sampling) << " failed for a track with : Track Pt "
                    << track.pt() << " Track Eta " << track.eta() << " Track Phi " << track.phi()
                    << (result.ok() ? "" : ": " + result.error().message()));
      continue;
    }
    current = std::move(*result->endParameters);

    const Acts::Vector3 position = current->position(gctx);
    LayerMatch match;
    match.sampling = sampling;
    match.eta = position.eta();
    match.phi = position.phi();
    match.deltaEta = cluster.etaSample(sampling) - match.eta;
    match.deltaPhi = P4Helpers::deltaPhi(cluster.phiSample(sampling), match.phi);
    if (flipSign) {
      match.deltaPhi = -match.deltaPhi;
    }
    ATH_MSG_DEBUG("matchAtCalo: " << CaloSampling::getSamplingName(sampling)
                  << " i, eta, phi, deta, dphi: " << i << " " << match.eta << " " << match.phi
                  << " " << match.deltaEta << " " << match.deltaPhi);
    matches.at(i) = match;
    ++nFound;
  }

  if (nFound == 0) {
    ATH_MSG_DEBUG("No sampling surface reached by a track with : Track Pt "
                  << track.pt() << " Track Eta " << track.eta() << " Track Phi " << track.phi());
    return std::nullopt;
  }
  return matches;
}

} // namespace ActsTrk
