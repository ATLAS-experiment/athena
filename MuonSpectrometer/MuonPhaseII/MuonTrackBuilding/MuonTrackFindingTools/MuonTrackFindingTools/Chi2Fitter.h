/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONTRACKFINDINGTOOLS_CHI2FITTER_H
#define MUONTRACKFINDINGTOOLS_CHI2FITTER_H

#include "Acts/Definitions/Algebra.hpp"
#include "Acts/Definitions/Common.hpp"
#include "Acts/EventData/MeasurementHelpers.hpp"
#include "Acts/EventData/MultiTrajectory.hpp"
#include "Acts/EventData/SourceLink.hpp"
#include "Acts/EventData/TrackContainer.hpp"
#include "Acts/EventData/TrackProxyConcept.hpp"
#include "Acts/EventData/Types.hpp"
#include "Acts/EventData/VectorMultiTrajectory.hpp"
#include "Acts/EventData/VectorTrackContainer.hpp"
#include "Acts/EventData/detail/CorrectedTransformationFreeToBound.hpp"
#include "Acts/Geometry/GeometryContext.hpp"
#include "Acts/Geometry/TrackingVolume.hpp"
#include "Acts/MagneticField/MagneticFieldContext.hpp"
#include "Acts/Material/Interactions.hpp"
#include "Acts/Propagator/DirectNavigator.hpp"
#include "Acts/Propagator/PropagatorOptions.hpp"
#include "Acts/Propagator/PropagatorState.hpp"
#include "Acts/Propagator/ActorList.hpp"
#include "Acts/Propagator/DefaultActor.hpp"
#include "Acts/Propagator/detail/PointwiseMaterialInteraction.hpp"

#include "Acts/TrackFitting/detail/VoidFitterComponents.hpp"
#include "Acts/Utilities/CalibrationContext.hpp"
#include "Acts/Utilities/Delegate.hpp"
#include "Acts/Utilities/Logger.hpp"
#include "Acts/Utilities/Result.hpp"
#include "Acts/Utilities/TrackHelpers.hpp"
#include "Acts/Definitions/Units.hpp"
#include "Acts/Utilities/MathHelpers.hpp"

#include <functional>
#include <limits>
#include <memory>
#include <type_traits>
#include <unordered_map>

#include "MuonTrackFindingTools/Chi2FitterError.h"
#include "MuonTrackFindingTools/MaterialProperties.h"
#include "MuonTrackFindingTools/Gx2fSystem.h"
#include "MuonTrackFindingTools/AlignmentEffects.h"

namespace MuonExperimental {
using namespace Acts;
using namespace Acts::UnitLiterals;

/// @addtogroup track_fitting
/// @{


/// Define a delegate which marks hits as outliers. Before the measurement is appened to
/// the global chi2 system, the track state is passed to the delegate. The track state
/// is rejected as outlier and not used in the chi2 minimization if a true value is recieved
template <ConstTrackStateProxyConcept track_state_t> 
  using Gx2OutlierFinder = Delegate<bool(track_state_t)>;

/// Extension struct which holds delegates to customise the GX2F behaviour
template <typename track_container_t>
struct Gx2FitterExtensions {

  using TrackStateContainerBackend = typename track_container_t::TrackStateContainerBackend;
  /// Type alias for mutable track state proxy from multi-trajectory
  using TrackStateProxy = typename TrackStateContainerBackend::TrackStateProxy;
  /// Type alias for const track state proxy from multi-trajectory
  using ConstTrackStateProxy = typename TrackStateContainerBackend::ConstTrackStateProxy;
  /// Type alias for track parameters from track state proxy
  using Parameters = typename TrackStateProxy::Parameters;
  /// Type alias for the track proxy backend
  using TrackProxy = typename track_container_t::TrackProxy;
  /// Type alias for the ConstTrack proxy backend
  using ConstTrackProxy = typename track_container_t::ConstTrackProxy;
   

  /// Type alias for calibrator delegate to process measurements
  using Calibrator =
      Delegate<void(const GeometryContext&, const CalibrationContext&,
                    const SourceLink&, TrackStateProxy)>;

  /// Type alias for outlier detection delegate
  using OutlierFinder = Gx2OutlierFinder<ConstTrackStateProxy>;
  /// Type alias of a delegate to retrieve the measured energy loss at a given
  /// surface e.g. from accumulating the calorimeter cell energies around the
  /// trajectory
  /// @param geoContext: The geometry context to align the surface in space
  /// @param calibContext: Calibration context to access the detector conditions
  /// @param pos: The position along the trajectory (global frame)
  /// @param dir: Track direction at the current position (global frame)
  /// @param matSurf: Reference to the material surface
  using ELossAccumulator = Delegate<Gx2fMaterialProperties::ELossAtSurface(
      const GeometryContext& geoContext, const CalibrationContext& calibContext,
      const Vector3& pos, const Vector3& dir, const Surface& matSurf)>;

  /// Type alias of a delegate which inspects the track created in the current
  /// iteration. If it returns true, the fit is aborted (e.g. if all hits of the
  /// track originate from a single muon station).
  /// @param track: Trajectory holding the track states of the current iteration.
  ///               The states carry the uncalibrated source links of the measurements.
  using FitAbortChecker =  Delegate<bool(const Acts::CalibrationContext& cctx,
                                         const ConstTrackProxy track)>;

  /// Default abort checker which never aborts the fit
  static bool neverAbort(const CalibrationContext&,
                        const ConstTrackProxy /*track*/) {
    return false;
  }

  /// The elossAcumulator is the hook to use the measured energy loss instead of
  /// the estimated energy loss from the tracking geometry. The accumulator is
  /// called at every material surface. If the accumulator returns a valid
  /// ELossAtSurface object i.e. the lost energy and the associated uncertainty
  /// need to be greater than zero, this value is taken instead of the
  /// parameterized energy loss from the Highland formula
  ELossAccumulator elossAccumulator;

  /// The Calibrator is a dedicated calibration algorithm that allows
  /// to calibrate measurements using track information, this could be
  /// e.g. sagging for wires, module deformations, etc.
  Calibrator calibrator;
  /// The abort checker is called in each iteration with the hits entering the
  /// fit. If it returns true, the fit is aborted with
  /// GlobalChiSquareFitterError::FitAbortedByChecker
  FitAbortChecker abortChecker;
  /// Retrieves the associated surface from a source link
  SourceLinkSurfaceAccessor surfaceAccessor;
  /// Delegate to reject outlier measurements
  OutlierFinder outlierFinder;

  /// Delegate to dynamically update the surface alignment during the fit
  Gx2AlignmentEffects::AlignmentUpdator alignmentUpdator{};

  /// Default constructor which connects the default void components
  Gx2FitterExtensions() {
    calibrator.template connect<&Acts::detail::voidFitterCalibrator<TrackStateContainerBackend>>();
    surfaceAccessor.connect<&Acts::detail::voidSurfaceAccessor>();
    elossAccumulator.connect<&Gx2fMaterialProperties::ELossAtSurface::invalidELoss>();
    abortChecker.template connect<&Gx2FitterExtensions::neverAbort>();
    outlierFinder.template connect<&Acts::detail::voidOutlierFinder<TrackStateContainerBackend>>();
  }
};


/// Combined options for the Global-Chi-Square fitter.
///
/// @tparam traj_t The trajectory type
template <TrackContainerFrontend track_container_t>
struct Gx2FitterOptions {
   /// PropagatorOptions with context.
  ///
  /// @param gctx The geometry context for this fit
  /// @param mctx The magnetic context for this fit
  /// @param cctx The calibration context for this fit
  /// @param extensions_ The global chi2 fitter extensions
  /// @param pOptions The plain propagator options
  Gx2FitterOptions(const GeometryContext& gctx,
                   const MagneticFieldContext& mctx,
                   const CalibrationContext& cctx,
                   Gx2FitterExtensions<track_container_t> extensions_,
                   const PropagatorPlainOptions& pOptions)
      : geoContext{gctx},
        magFieldContext{mctx},
        calibrationContext{cctx},
        extensions{std::move(extensions_)},
        propagatorPlainOptions{pOptions}{}


  /// Context object for the geometry
  std::reference_wrapper<const GeometryContext> geoContext;
  /// Context object for the magnetic field
  std::reference_wrapper<const MagneticFieldContext> magFieldContext;
  /// context object for the calibration
  std::reference_wrapper<const CalibrationContext> calibrationContext;

  /// Extensions for calibration and outlier finding
  Gx2FitterExtensions<track_container_t> extensions;

  /// The trivial propagator options
  PropagatorPlainOptions propagatorPlainOptions;
  
  /// Mutable geometry context to cache the upddated surface alignment 
  /// constants from the AEOTs
  GeometryContext alignmentContext{GeometryContext::dangerouslyDefaultConstruct()};

  /// List of measurements to fit
  std::span<const SourceLink> measurements{};
  /// List of alignment effects on track
  std::span<Gx2AlignmentEffects> alignmentEffects{};

  /// Whether to consider multiple scattering
  bool doMultipleScattering = false;

  /// Whether to consider energy loss
  bool doEnergyLoss = false;

  /// Flag to toggle whether material is fitted simultaneously with
  /// the track parameters or whether the material update is just
  /// a small adjustment to the track parameters
  bool includeMaterialInIter = true;

  /// Cutoff value on the scattering uncertainty to fine tune the number of
  /// scattering angles in the fit. Instead of creating scattering states at
  /// each material surface, a scatterer is only created if the uncertainy on
  /// the theta scattering angle exceeds the threshold. Otherwise the material
  /// is accumulated
  double scatteringCutOff = 0.;
  /// Cutoff value on the energy loss to fine tune the number of energy loss
  /// parameters in the fit
  double elossCutOff = 0.;
  /// Scale factor translating the mean radiative energy loss into its
  /// uncertainty, which is added in quadrature to the ionisation uncertainty
  double radiativeSigmaScale = 1.;

  /// Whether to include non-linear correction during global to local
  /// transformation
  FreeToBoundCorrection freeToBoundCorrection{false};

  /// Max number of iterations during the fit (abort condition)
  std::uint32_t nUpdateMax = 5;

  /// Check for convergence (abort condition). Set to 0 to skip.
  double relChi2changeCutOff = 1e-5;
  /// Convergence criterion on the reduced chi2. The fit 
  /// is covnerged if the reduced chi2 falls below the threshold
  double goodChi2{0.1};
  /// Cut on the minimal momentum. If the momentum falls below
  /// the threshold the fit is aborted
  double momentumCutOff{100._MeV};
  
  /// Abort the fit if one of its propagations reverses the direction in more
  /// than this number of consecutive steps (back and forth across a surface
  /// without progress). Set to 0 to skip.
  std::uint32_t maxDirectionFlips{10};
};

/// Result container for a global chi-square fit.
template <MutableMultiTrajectoryBackend traj_t>
struct Gx2FitterResult {
  /// Fitted states that the actor has handled.
  traj_t* fittedStates{nullptr};

  /// The materialMap stores for each visited surface their scattering
  /// properties
  Gx2fMaterialMap_t materialMap{};
  /// This is the index of the 'tip' of the track stored in multitrajectory.
  /// This corresponds to the last measurement state in the multitrajectory.
  /// Since this KF only stores one trajectory, it is unambiguous.
  /// Acts::TrackTraits::kInvalid is the start of a trajectory.
  std::size_t lastMeasurementIndex = Acts::kTrackIndexInvalid;

  /// This is the index of the 'tip' of the states stored in multitrajectory.
  /// This corresponds to the last state in the multitrajectory.
  /// Since this KF only stores one trajectory, it is unambiguous.
  /// Acts::TrackTraits::kInvalid is the start of a trajectory.
  std::size_t lastTrackIndex = Acts::kTrackIndexInvalid;

  /// Counter for states with non-outlier measurements
  std::uint32_t measurementStates{0ul};

  /// Counter for measurements holes
  /// A hole correspond to a surface with an associated detector element with no
  /// associated measurement. Holes are only taken into account if they are
  /// between the first and last measurements.
  std::size_t measurementHoles{0ul};

  /// Indicator if track fitting has been done
  bool finished = false;

  /// Measurement surfaces without hits
  std::vector<const Surface*> missedActiveSurfaces;

  /// Protection against wiggling propagators
  /// Signed path length after the previous step
  double lastPathLength = 0.;
  /// Signed length of the previous step
  double lastStepLength = 0.;
  /// Number of consecutive steps that reversed the direction
  std::uint32_t nDirectionFlips = 0;

  /// Surface handled in the previous actor call
  const Surface* lastSurface{nullptr};
};


/// Process measurements and fill the aMatrix and bVector
///
/// The function processes each measurement for the GX2F Actor fitting process.
/// It extracts the information from the track state and adds it to aMatrix,
/// bVector, and chi2sum.
///
/// @tparam kMeasDim Number of dimensions of the measurement
/// @tparam track_state_t The type of the track state
///
/// @param extendedSystem All parameters of the current equation system to update
/// @param jacobianFromStart The Jacobian matrix from start to the current state
/// @param outlierFinder: Delegate to reject measurements as outlier
/// @param trackState The track state to analyse
/// @param logger A logger instance
template <std::size_t kMeasDim, 
          TrackStateProxyConcept track_state_t>
void addMeasurementToGx2fSums(Gx2fSystem& extendedSystem,
                              const std::span<const BoundMatrix> jacobianFromStart,
                              const std::span<const Gx2fMaterialProperties> materialComponents,
                              track_state_t trackState,
                              const Gx2OutlierFinder<typename track_state_t::ConstProxyType>& outlierFinder,
                              Gx2AlignmentEffectsContainer& alignmentEffects,
                              const Logger& logger) {

  // A projector used for scattering. By using Jacobian * phiThetaProjector one
  // gets only the derivatives for the variables phi and theta.
  static const Acts::Matrix<eBoundSize, 2> phiThetaProjector = [] {
    Acts::Matrix<eBoundSize, 2> m = Acts::Matrix<eBoundSize, 2>::Zero();
    m(eBoundPhi, 0) = 1.0;
    m(eBoundTheta, 1) = 1.0;
    return m;
  }();

  // A projector used for scattering and energy loss. By using Jacobian *
  // phiThetaQOverPProjector one gets the derivatives for the variables phi,
  // theta, and q/p.
  static const Acts::Matrix<eBoundSize, 3> phiThetaQOverPProjector = [] {
    Acts::Matrix<eBoundSize, 3> m = Acts::Matrix<eBoundSize, 3>::Zero();
    m(eBoundPhi, 0) = 1.0;
    m(eBoundTheta, 1) = 1.0;
    m(eBoundQOverP, 2) = 1.0;
    return m;
  }();
  /// Projector to map only the energy loss effects
  static const Acts::Matrix<eBoundSize, 1> qOverPProjector = [] {
    Acts::Matrix<eBoundSize, 1> m = Acts::Matrix<eBoundSize, 1>::Zero();
    m(eBoundQOverP, 0) = 1.0;
    return m;
  }();

                    
  const SquareMatrix<kMeasDim> covarianceMeasurement =
        trackState.template calibratedCovariance<kMeasDim>();

  const BoundVector predicted = trackState.smoothed();

  const Vector<kMeasDim> measurement = trackState.template calibrated<kMeasDim>();

  const Matrix<kMeasDim, eBoundSize> projector = trackState.template projectorSubspaceHelper<kMeasDim>().projector();

  using track_state_ct = typename track_state_t::ConstProxyType;

  track_state_ct cTrackState{trackState};
  // First, we try to invert the covariance matrix. If the inversion fails, we
  // can already abort.
  const auto safeInvCovMeasurement = safeInverse(covarianceMeasurement);
  if (!safeInvCovMeasurement) {
    ACTS_WARNING(__func__<<"<"<<kMeasDim<<">() - safeInvCovMeasurement failed.");
    ACTS_VERBOSE(__func__<<"<"<<kMeasDim<<">() - covarianceMeasurement:\n" << covarianceMeasurement);
    return;
  }

  if (alignmentEffects.isValid()) {
      if (const Gx2AlignmentEffects* aeot = alignmentEffects.get(trackState.referenceSurface()); aeot != nullptr) {
          auto aeotShift = aeot->alignmentShift(alignmentEffects.unalignedContext(),
                                                cTrackState,
                                                alignmentEffects.alignmentUpdator(),
                                                alignmentEffects.alignedContext(),
                                                logger);
          if (!aeotShift.ok()) {
              ACTS_WARNING(__func__<<"<"<<kMeasDim<<">() "<<__LINE__<<" - Cannot calculate the AEOT");
              return;
          }
      }
  }

  ACTS_DEBUG(__func__<<"<"<<kMeasDim<<">() - Jacobian size: " << jacobianFromStart.size()
              <<", material states: "<<materialComponents.size() <<", chi2 system: " <<extendedSystem.nDims());
  // Create an extended Jacobian. This one contains only eBoundSize rows,
  // because the rest is irrelevant. We fill it in the next steps.
  // TODO make dimsExtendedParams template with unrolling
  Eigen::MatrixXd extendedJacobian = Eigen::MatrixXd::Zero(eBoundSize, extendedSystem.nDims());

  
  // This part of the Jacobian comes from the material-less propagation
  extendedJacobian.topLeftCorner<eBoundSize, eBoundSize>() = jacobianFromStart[0];

  // If we have material, loop here over all Jacobians. We add extra columns for
  // their phi-theta projections. These parts account for the propagation of the
  // scattering angles. if energy loss is enabled, we also add the q/p
  // projection.
  assert(jacobianFromStart.size()  == materialComponents.size() + 1ul);
  for (std::size_t matSurface = 1; matSurface < jacobianFromStart.size(); ++matSurface) {
    const BoundMatrix& jac = jacobianFromStart[matSurface];

    // The position, where we need to insert the values in the extended Jacobian
    // accounting for material effects
    const Gx2fMaterialProperties& materialState = materialComponents[matSurface - 1];
    ACTS_VERBOSE(__func__<<"<"<<kMeasDim<<">() - Update material jacobian associated with surface @" << materialState.geometryId()
                <<", index: "<<materialState.gx2fSystemIndex()
                <<", surface no: "<<materialState.materialSurfaceNumber().value_or(-1)
                << ", dimension: "<<materialState.nDim());
    // check if energy loss is enabled, if yes, we need to add the q/p
    // projection in the extended jacobian
    switch (materialState.nDim()) {
      case 1: {  // energy loss only
        Acts::Matrix<eBoundSize, 1> proj = qOverPProjector;
        proj(eBoundQOverP, 0) = materialState.qOverPderiv();
        extendedJacobian.block<eBoundSize, 1>(0, materialState.gx2fSystemIndex()) = jac * proj;
        break;
      } case 2: {// scattering only
        extendedJacobian.block<eBoundSize, 2>(0, materialState.gx2fSystemIndex()) = jac * phiThetaProjector;
        break;
      } case 3: {  // scattering and energy loss
        Acts::Matrix<eBoundSize, 3> proj = phiThetaQOverPProjector;
        proj(eBoundQOverP, 2) = materialState.qOverPderiv();
        extendedJacobian.block<eBoundSize, 3>(0, materialState.gx2fSystemIndex()) = jac * proj;
        break;
      } default:
        ACTS_ERROR(__func__<<"<"<<kMeasDim<<">() - Invalid material dimension: "
                   << materialState.nDim() << " - this should be 1, 2, or 3.");
        throw std::domain_error("Invalid material dimension.");
    }
  }

  const Eigen::MatrixXd projJacobian = projector * extendedJacobian;
  const Eigen::VectorXd projPredicted = projector * predicted;

  const Eigen::VectorXd residual = measurement - projPredicted;
 
  trackState.chi2() =  (residual.transpose() * (*safeInvCovMeasurement) * residual)(0,0);
  
  if (outlierFinder(cTrackState)) {
      ACTS_VERBOSE(__func__<<"<"<<kMeasDim<<">() - Reject measurement @ "<<trackState.referenceSurface().geometryId()<<
                  " as it's marked by the outlier finder ");
      trackState.typeFlags().setIsOutlier(true);
      return;
  }
  // Finally contribute to chi2sum, aMatrix, and bVector
  extendedSystem.chi2() += trackState.chi2();

  extendedSystem.aMatrix() +=
      (projJacobian.transpose() * (*safeInvCovMeasurement) * projJacobian)
          .eval();

  extendedSystem.bVector() +=
      (residual.transpose() * (*safeInvCovMeasurement) * projJacobian)
          .eval()
          .transpose();

  extendedSystem.ndf() += kMeasDim;

  ACTS_VERBOSE(__func__<<"<"<<kMeasDim<<">() - Measurement contributions:\n"
      << "    predicted:   " << predicted.transpose() << "\n"
      << "    measurement: " << measurement.transpose() << "\n"
      << "    covarianceMeasurement:\n"
      << covarianceMeasurement << "\n"
      << "    projector:\n"
      << projector.eval() << "\n"
      << "    projJacobian:\n"
      << projJacobian.eval() << "\n"
      << "    projPredicted: " << (projPredicted.transpose()).eval() << "\n"
      << "    residual: " << (residual.transpose()).eval() << "\n"
      << "    extendedJacobian:\n"
      << extendedJacobian << "\n"
      << "    aMatrix contribution:\n"
      << (projJacobian.transpose() * (*safeInvCovMeasurement) * projJacobian)
             .eval()
      << "\n"
      << "    bVector contribution: "
      << (residual.transpose() * (*safeInvCovMeasurement) * projJacobian).eval()
      << "\n"
      << "    chi2sum contribution: "<<trackState.chi2()
      << "\n"
      << "    safeInvCovMeasurement:\n"
      << (*safeInvCovMeasurement));
}

/// Fill the GX2F system with data from a track
///
/// This function processes a track proxy and updates the aMatrix, bVector, and
/// chi2 values for the GX2F fitting system. It considers material only if
/// multiple scattering is enabled.
///
/// @tparam track_proxy_t The type of the track proxy
///
/// @param track A constant track proxy to inspect
/// @param multipleScattering Flag to consider multiple scattering in the calculation
/// @param materialMap Map of geometry identifiers to scattering properties,
///        containing scattering angles and validation status
/// @param logger A logger instance
/// @param extendedSystem All parameters of the current equation system
template <TrackProxyConcept track_proxy_t>
void fillGx2fSystem(Gx2fSystem& extendedSystem,
                    track_proxy_t track,
                    const Gx2fMaterialMap_t& materialMap,
                    const Gx2OutlierFinder<typename track_proxy_t::ConstTrackStateProxy>& outlierFinder,
                    Gx2AlignmentEffectsContainer& alignmentEffects,
                    const Logger& logger) {
  
  std::vector<BoundMatrix> jacobianFromStart{BoundMatrix::Identity()};

  std::size_t nMaterialStates{};

  for (const auto& trackState : track.trackStates()) {
    // Get and store geoId for the current surface
    const GeometryIdentifier geoId = trackState.referenceSurface().geometryId();
    ACTS_DEBUG("Start to investigate trackState on surface " << geoId);
    const auto typeFlags = trackState.typeFlags();

    // update all Jacobians from start for every track state
    for (auto& jac : jacobianFromStart) {
      jac = trackState.jacobian() * jac;
    }

    // Skip the hole states
    if (!typeFlags.hasMeasurement() && !typeFlags.hasMaterial()) {
      ACTS_DEBUG("    Skip state.");
      continue;
    }

    // Handle measurement
    if (typeFlags.hasMeasurement()) {
      ACTS_DEBUG("    Handle measurement. ");

      const auto measDim = trackState.calibratedSize();

      if (measDim < 1 || 6 < measDim) {
        ACTS_ERROR("Can not process state with measurement with "<< measDim << " dimensions.");
        throw std::domain_error("Found measurement with less than 1 or more than 6 dimension(s).");
      }
      visit_measurement(measDim, [&](auto N) {
        addMeasurementToGx2fSums<N>(extendedSystem, jacobianFromStart,
                                    std::span{materialMap.begin(), std::next(materialMap.begin(), nMaterialStates)},
                                    trackState, outlierFinder, alignmentEffects, logger);
      });
    }

    // Handle material
    if (typeFlags.hasMaterial()) {
      ACTS_DEBUG("    Handle material");
      const auto materialMapId = std::ranges::find_if(materialMap, [&geoId](const Gx2fMaterialProperties& material){
            return material.geometryId() == geoId;
      });
      if (materialMapId == materialMap.end()) {
        ACTS_DEBUG("No material properties found for surface " << geoId);
        continue;
      }
      if (materialMapId->energyLoss().isValid()) {
        ACTS_VERBOSE("The material surface carries energy loss");
      }
    
      materialMapId->contributionToGx2fSums(extendedSystem, 
                                            trackState.smoothed()[eBoundTheta], 
                                            logger());

      // After an energy loss, the q/p of the state changes as
      // (q/p)' = g(q/p, E). By the chain rule, the q/p row of *every*
      // accumulated Jacobian (the one of the start parameters and the ones of
      // all previous material surfaces) needs to be scaled by d(q/p)'/d(q/p),
      // such that the sensitivity of the later measurements to an upstream
      // parameter is propagated through this loss. The Jacobian of the current
      // surface is appended afterwards and starts from the updated q/p.
      if (materialMapId->energyLoss().isValid()) {
        ACTS_DEBUG("    Update Jacobian for q/p after material surface "
                   << geoId << " with ratio " << materialMapId->qOverPratio());
        for (auto& jac : jacobianFromStart) {
          jac.row(eBoundQOverP) *= materialMapId->qOverPratio();
        }
      }
      ++nMaterialStates;
      // Add for this material a new Jacobian, starting from this surface.
      jacobianFromStart.emplace_back(BoundMatrix::Identity());
    }
  }
}

/// Global Chi Square fitter (GX2F) implementation.
///
/// @tparam propagator_t Type of the propagation class
///
/// TODO Write description
template <typename propagator_t, TrackContainerFrontend track_container_t>
class Gx2Fitter {
  /// The navigator type
  using Gx2fNavigator = typename propagator_t::Navigator;

  using TrackStateContainerBackend = typename track_container_t::TrackStateContainerBackend;

  /// Type alias for mutable track state proxy from multi-trajectory
  using TrackStateProxy = typename TrackStateContainerBackend::TrackStateProxy;
  /// Type alias for const track state proxy from multi-trajectory
  using ConstTrackStateProxy = typename TrackStateContainerBackend::ConstTrackStateProxy;


  static constexpr auto kInvalid = kTrackIndexInvalid;

 public:
  /// Constructor for the Global Chi-Square Fitter
  ///
  /// Initializes the fitter with a propagator and optional logger.
  /// The fitter uses iterative fitting with a linear equation system
  /// to minimize chi-squared including multiple scattering effects.
  ///
  /// @param pPropagator The propagator instance for track propagation
  /// @param _logger Logger instance for debugging output (optional)
  explicit Gx2Fitter(const propagator_t& pPropagator,
                     std::shared_ptr<const TrackingGeometry> trackingGeometry,
                     std::unique_ptr<const Logger> log =
                         getDefaultLogger("Gx2Fitter", Logging::INFO))
    requires(!std::is_same_v<Gx2fNavigator, DirectNavigator>)
      : m_propagator(pPropagator),
        m_trackingGeometry{trackingGeometry}, 
        m_logger{std::move(log)} {}

  /// Name of the column storing the number of iterations needed to converge 
  static constexpr std::string_view s_gx2fnUpdateColumn ="Gx2fnUpdateColumn";
  /// Name of the column storing the theta scattering angles
  static constexpr std::string_view s_gx2fThetaScatteringColumn = "Gx2fThetaScatteringColumn";
  /// Name of the column storing the phi scattering angles
  static constexpr std::string_view s_gx2fPhiScatteringColumn = "Gx2fPhiScatteringColumn";
  /// Name of the column storing the energy loss 
  static constexpr std::string_view s_gx2fEnergyLossColumn = "Gx2fEnergyLossColumn";
  private:

/// Mask for the track states. We don't need Predicted and Filtered
  static constexpr TrackStatePropMask s_trackStateMask = TrackStatePropMask::Smoothed |
                                              TrackStatePropMask::Jacobian |
                                              TrackStatePropMask::Calibrated;
  /// The propagator for the transport and material update
  propagator_t m_propagator;

  std::shared_ptr<const TrackingGeometry> m_trackingGeometry{};

  /// The logger instance
  std::unique_ptr<const Logger> m_logger;
  const Logger& logger() const { return *m_logger; }

  /// Propagator Actor plugin for the GX2F
  ///
  /// @tparam parameters_t The type of parameters used for "local" parameters.
  /// @tparam calibrator_t The type of calibrator
  /// @tparam outlier_finder_t Type of the outlier finder class
  ///
  /// The GX2F Actor does not rely on the measurements to be sorted along the
  /// track.
  class GX2FActor {
   public:
    /// Type alias for the actor state
    using State = Gx2FitterResult<TrackStateContainerBackend>;


    /// Allows retrieving measurements for a surface
    const std::unordered_map<const Surface*, SourceLink>* inputMeasurements{};

      /// Switch to toggle whether material effects should be taken into account
    bool doMaterial{false};

    /// Pointer to the fit options steering the fit 
    const Gx2FitterOptions<track_container_t>* options{nullptr};
    /// Start parameters of the track fit. The hypothesis is needed
    /// to estimate the material effects
    const BoundTrackParameters* startParameters = nullptr;

    /// Gx2f actor operation
    ///
    /// @tparam propagator_state_t is the type of Propagator state
    /// @tparam stepper_t Type of the stepper
    /// @tparam navigator_t Type of the navigator
    ///
    /// @param state is the mutable propagator state object
    /// @param stepper The stepper in use
    /// @param navigator The navigator in use
    /// @param result is the mutable result state object
    template <typename propagator_state_t, typename stepper_t,
              typename navigator_t>
    Result<void> act(propagator_state_t& state, const stepper_t& stepper,
                     const navigator_t& navigator, State& result,
                     const Logger& logger) const {
      assert(result.fittedStates && "No MultiTrajectory set");
      assert(options && "No options are set");

      
      
      if (stepper.absoluteMomentum(state.stepping) < options->momentumCutOff) {
      ACTS_DEBUG("Absolute momentum "
                 << stepper.absoluteMomentum(state.stepping)
                 << " below the cut-off of " << options->momentumCutOff
                 << ". Abort the propagation.");
      return Result<void>::failure(
          GlobalChiSquareFitterError::MomentumBelowCutOff);
    }
    if (options->maxDirectionFlips > 0 && state.stage == Acts::PropagatorStage::postStep) {
       const double stepLength = state.pathLength - result.lastPathLength;
      result.lastPathLength = state.pathLength;
      result.nDirectionFlips = stepLength * result.lastStepLength < 0.
                                 ? result.nDirectionFlips + 1
                                 : 0;
      result.lastStepLength = stepLength;

      if (result.nDirectionFlips > options->maxDirectionFlips) {
        ACTS_DEBUG("The last " << result.nDirectionFlips
                             << " steps reversed the direction of the "
                                "previous step. Abort the propagation.");
        return Result<void>::failure(GlobalChiSquareFitterError::DirectionFlipLimitReached);
      }
    }
      
      // Check if we can stop to propagate
      if (result.measurementStates == inputMeasurements->size()) {
        ACTS_DEBUG("Actor: finish: All measurements have been found.");
        result.finished = true;
      } else if (state.navigation.navigationBreak) {
        ACTS_DEBUG("Actor: finish: navigationBreak.");
        result.finished = true;
      }

      // End the propagation and return to the fitter
      if (result.finished) {
        // Remove the missing surfaces that occur after the last measurement
        if (result.measurementStates > 0) {
          result.missedActiveSurfaces.resize(result.measurementHoles);
        }

        return Result<void>::success();
      }

      // We are only interested in surfaces. If we are not on a surface, we
      // continue the navigation
      const Surface* surface = navigator.currentSurface(state.navigation);
      if (surface == nullptr) {
        return Result<void>::success();
      }
      // Handle a surface reported again without another surface in between
      // only once (e.g. the start surface before and after the first i.e a zero length step)
      if (surface == result.lastSurface) {
        ACTS_DEBUG("Surface " << surface->geometryId()
                              << " was handled in the previous call. Skip it.");
        return Result<void>::success();
      }
      result.lastSurface = surface;

      const GeometryIdentifier geoId = surface->geometryId();
      ACTS_DEBUG("Surface "
                 << geoId << ", " << surface->bounds() << " detected. "
                 << "Sensitive: " << (surface->isSensitive() ? "yes" : "no")
                 << ", has material: "
                 << (surface->hasMaterial() ? "yes" : "no"));

      auto matFillResult = fillMaterialMap(state, stepper, navigator, result, logger);
      if (!matFillResult.ok()) {
        return matFillResult.error();
      }

      auto trackStateResult = makeTrackState(state, stepper, navigator, result, logger);
      if (!trackStateResult.ok()) {
        return trackStateResult.error();
      }
      // Here we handle all measurements
      if (auto sourceLinkIt = inputMeasurements->find(surface);
          sourceLinkIt != inputMeasurements->end()) {

        result.lastMeasurementIndex = result.lastTrackIndex;

        // TODO check for outlier first
        // We count the state with measurement
        ++result.measurementStates;

        // Update the number of holes count only when encountering a
        // measurement
        result.measurementHoles = result.missedActiveSurfaces.size();

        return Result<void>::success();
      }

      ACTS_DEBUG("    The surface contains no measurement/material/hole.");
      return Result<void>::success();
    }

    /// Create a track state on the current surface if it is sensitive or 
    /// carries material. If the surface has a non-zero energy loss value,
    /// the momentum is corrected accordingly
    /// @tparam propagator_state_t 
    /// @tparam stepper_t 
    /// @tparam navigator_t 
    /// @param state 
    /// @param stepper 
    /// @param navigator 
    /// @param result 
    /// @param logger 
    /// @return  
    template <typename propagator_state_t, typename stepper_t,
              typename navigator_t>
    Result<void> makeTrackState(propagator_state_t& state,
                                const stepper_t& stepper,
                                const navigator_t& navigator,
                                State& result,
                                const Logger& logger) const {
      const Surface* surface = navigator.currentSurface(state.navigation);

      const GeometryIdentifier geoId = surface->geometryId();

      auto sourceLinkIt = inputMeasurements->find(surface);
      Gx2fMaterialMap_t::iterator materialItr =  
          surface->hasMaterial() ? std::ranges::find_if(result.materialMap, 
                                                        [&geoId](const Gx2fMaterialProperties& knownMat){
                                                            return knownMat.geometryId() == geoId;
                                                        }) : result.materialMap.end();
      const bool isSensitive =
          surface->isSensitive() || sourceLinkIt != inputMeasurements->end();
      const bool hasMaterial = materialItr != result.materialMap.end() &&
                               materialItr->isValid();
      /// The surface is neither sensitive or it carries material
      if (!isSensitive && !hasMaterial) {
        return Result<void>::success();
      }

      auto& fittedStates = *result.fittedStates;

      // Add a <trackStateMask> TrackState entry multi trajectory. This
      // allocates storage for all components, which we will set later.
      TrackStateProxy trackStateProxy = fittedStates.makeTrackState(
          s_trackStateMask, result.lastTrackIndex);

      result.lastTrackIndex = trackStateProxy.index();

      auto typeFlags = trackStateProxy.typeFlags();
      typeFlags.setHasParameters();

      // Transport the covariance to the surface
      auto transportRes = stepper.transportToBound(
          state.stepping, *surface, options->freeToBoundCorrection);
      if (!transportRes.ok()) {
        return transportRes.error();
      }

      // Set the trackStateProxy components with the state from the ongoing
      // propagation
      trackStateProxy.setReferenceSurface(surface->getSharedPtr());

      // Not const since, we might need to update with scattering angles
      auto res = stepper.boundParameters(state.stepping, *surface);
      if (!res.ok()) {
        return res.error();
      }
      // Not const since, we might need to update with scattering angles
      auto& boundParams = *res;

      trackStateProxy.smoothedCovariance() = stepper.covariance(state.stepping).value();
      trackStateProxy.jacobian() = *transportRes;
      trackStateProxy.pathLength() = stepper.pathLength(state.stepping);

      /// There is no material update
      if (hasMaterial) {
        typeFlags.setHasMaterial();

        // track
        ACTS_DEBUG("    Update parameters with material effects.");
        ACTS_VERBOSE("        boundParams before the update: "
                     << boundParams.parameters().transpose());

        materialItr->updateTrackParameters(boundParams);
#ifdef ACTIVATE_LATER
        if (options->doEnergyLoss){
          trackStateProxy.template component<double>(Acts::hashString(s_gx2fEnergyLossColumn)) = materialItr->lostEnergy();
        }
        if (options->doMultipleScattering){
          trackStateProxy.template component<double>(Acts::hashString(s_gx2fThetaScatteringColumn)) = materialItr->deltaTheta();
          trackStateProxy.template component<double>(Acts::hashString(s_gx2fPhiScatteringColumn)) = materialItr->deltaPhi();
        }
#endif       
        ACTS_DEBUG("        boundParams after the update: "<< boundParams.parameters().transpose());

        stepper.update(state.stepping,
                       transformBoundToFreeParameters(
                           trackStateProxy.referenceSurface(), state.geoContext,
                           boundParams.parameters()),
                       boundParams.parameters(),
                       trackStateProxy.smoothedCovariance(), *surface);
      }

      // Fill the track state
      trackStateProxy.smoothed() = boundParams.parameters();
      if (!isSensitive) {
        return Result<void>::success();
      }

      if (sourceLinkIt == inputMeasurements->end()) {
        typeFlags.setIsHole();
        return Result<void>::success();
      }
      typeFlags.setIsMeasurement();
      trackStateProxy.setUncalibratedSourceLink(SourceLink{sourceLinkIt->second});

      // We have smoothed parameters, so calibrate the uncalibrated input
      // measurement
      options->extensions.calibrator(state.geoContext, options->calibrationContext,
                                     sourceLinkIt->second, trackStateProxy);

      return Result<void>::success();
    }
    ///
    /// @tparam propagator_state_t is the type of Propagator state
    /// @tparam stepper_t Type of the stepper
    /// @tparam navigator_t Type of the navigator

    /// @param state is the mutable propagator state object
    /// @param stepper The stepper in use
    /// @param navigator The navigator in use
    /// @param result is the mutable result state object
    /// @param logger: The ACTS logging object
    template <typename propagator_state_t, typename stepper_t,
              typename navigator_t>
    Result<void> fillMaterialMap(propagator_state_t& state,
                                 const stepper_t& stepper,
                                 const navigator_t& navigator,
                                 State& result,
                                 const Logger& logger) const {
      if ((!options->doMultipleScattering && !options->doEnergyLoss) || !doMaterial) {
        ACTS_VERBOSE(__func__<< " | Multiple scattering and energy loss are disabled. Returning");
        return Result<void>::success();
      }
      const Surface* surface = navigator.currentSurface(state.navigation);
      const GeometryIdentifier geoId = surface->geometryId();
      if (!surface->hasMaterial()) {
        ACTS_VERBOSE(__func__<<" | The surface "<<geoId<<" does not carry any material");
        return Result<void>::success();
      }

      const Result<MaterialSlab> slabResult =
          Acts::detail::evaluateMaterialSlab(
              state, stepper, *surface,
              Acts::detail::determineMaterialUpdateMode(
                  state, navigator, MaterialUpdateMode::FullUpdate));
      if (!slabResult.ok()) {
        ACTS_DEBUG(__func__ << " | "
                            << "Failed to evaluate material slab: "
                            
                            << slabResult.error());
        return Result<void>::failure(slabResult.error());
      }
      const MaterialSlab& slab = *slabResult;
      const bool goodSlab = !slab.isVacuum();

      // Found material - add a scatteringAngles entry if not done yet and
      // energy loss if enabled. Handling will happen later
      ACTS_DEBUG("    The surface contains material ...");

      using ScatteringAtSurface = Gx2fMaterialProperties::ScatteringAtSurface;
      using ELossAtSurface = Gx2fMaterialProperties::ELossAtSurface;

      ELossAtSurface eLoss{};
      ScatteringAtSurface scatterer{};

      /// Check whether the material state is already in the map
      Gx2fMaterialMap_t::iterator mapItr = 
            std::ranges::find_if(result.materialMap, [&geoId](const Gx2fMaterialProperties& knownMat) {
                                  return knownMat.geometryId() == geoId;
                                });
      /// Append the material state to the map
      if (mapItr == result.materialMap.end()) {
          result.materialMap.emplace_back(geoId);
          ACTS_DEBUG("Create new material state for surface "<<geoId
                    <<", n states: "<<result.materialMap.size());
          mapItr = std::next(result.materialMap.end(),-1);
      }
      /// Search for upstream material which has too little scattering or
      /// accumulated energy loss. Carry the states over
      std::span upstreamStates{result.materialMap.begin(), mapItr};
      auto upsteamMaterial = std::ranges::reverse_view(upstreamStates);

      const double qOverP = stepper.qOverP(state.stepping);
      const auto& particle = startParameters->particleHypothesis();
          
      if (options->doMultipleScattering) {
        if (goodSlab) {
          scatterer = ScatteringAtSurface{slab, particle, qOverP};
          ACTS_VERBOSE("        The Highland formula gives sigma = " << scatterer.sigma());
        } else {
          ACTS_VERBOSE("        Material slab is not valid.");
        }
        /// Check if scattering uncertainties from upstream shall be accumulated
        if (auto accScatItr = std::ranges::find_if(upsteamMaterial, 
          [&](const Gx2fMaterialProperties& materialState){
            return materialState.materialSurfaceNumber().has_value() &&
                   materialState.scatterer().isValid() && 
                   materialState.scatterer().sigma() < options->scatteringCutOff;
          }); accScatItr != upsteamMaterial.end()) {
          ACTS_VERBOSE("Merge scattering state with upstream state "<<accScatItr->scatterer().sigma()<<", "
                      <<accScatItr->geometryId());
          scatterer += accScatItr->scatterer();
          ACTS_VERBOSE(" Scattering uncertainty after merging "<<scatterer.sigma());
          /// Reset the material upstream
          accScatItr->updateScatterer(ScatteringAtSurface{});
          ///
          for (Gx2fMaterialProperties& downMaterial : std::ranges::subrange(upsteamMaterial.begin(), accScatItr)) {
            if (downMaterial.isValid()) {
              downMaterial.setGx2fSystemIndex(downMaterial.gx2fSystemIndex() - 2);
            }
          }
        }
      }
      if (options->doEnergyLoss) {
        eLoss = options->extensions.elossAccumulator(
            state.geoContext, options->calibrationContext,
            stepper.position(state.stepping), stepper.direction(state.stepping),
            *surface);
        /// There is measurement of the energy loss but the surface material
        /// is good. Calculate the expected energy loss from Bethe-Bloch.
        if (!eLoss.isValid() && goodSlab) {
          ACTS_VERBOSE("The particle has momentum " << particle.extractMomentum(qOverP)
                       << " and charge " << particle.absoluteCharge());
          eLoss = ELossAtSurface{slab, particle, qOverP, options->radiativeSigmaScale};
          ACTS_VERBOSE("        Energy loss estimated to "
                       << eLoss.lostEnergy() << " with uncertainty "
                       << eLoss.lostSigma()<<"("<<eLoss.lostSigma()/std::abs(eLoss.lostEnergy())<<")");
        }
        ///
        if (auto accElossItr = std::ranges::find_if(upsteamMaterial, 
            [&](const Gx2fMaterialProperties& materialState){
                return materialState.materialSurfaceNumber().has_value() &&
                        materialState.energyLoss().isValid() &&
                        materialState.energyLoss().lostEnergy() < options->elossCutOff; 
            }); accElossItr != upsteamMaterial.end()) {
            eLoss += accElossItr->energyLoss();
            /// Reset the energy loss upstream
            accElossItr->updateELossMeasurement(ELossAtSurface{});
            for (Gx2fMaterialProperties& downMaterial : std::ranges::subrange(upsteamMaterial.begin(), accElossItr)) {
              if (downMaterial.isValid()) {
                downMaterial.setGx2fSystemIndex(downMaterial.gx2fSystemIndex() - 1);
              }
            }
        }
      }
      ACTS_DEBUG("    ... add entry in material map with scattering "
                 << scatterer.sigma() << " and energy loss "
                 << eLoss.lostEnergy());
      
      /// The energy loss of the state is (re)initialized, if the state is new or
      /// if its loss has been merged into a downstream state before.
      const bool freshELoss = !mapItr->energyLoss().isValid();
      /// Set the energy loss
      mapItr->updateELossMeasurement(std::move(eLoss));
      /// If the contribution is too small then just truncate it for the moment.
      /// A small loss is likely merged into a downstream state later on. If the
      /// loss was applied here to the trajectory, it would be subtracted twice.
      if (mapItr->energyLoss().lostEnergy() < options->elossCutOff && freshELoss) {
          mapItr->setLostEnergy(0.);
      }
      /// Set the scatterer
      mapItr->updateScatterer(std::move(scatterer));
      /// Find the first upstream Material to check the surface number
      if (auto prevStateItr = std::ranges::find_if(upsteamMaterial, 
          [](const Gx2fMaterialProperties& material) {
              return material.isValid();
          });  prevStateItr != upsteamMaterial.end()) {
          mapItr->setMaterialSurfaceNumber(prevStateItr->materialSurfaceNumber().value() + 1u);
          ACTS_DEBUG("Material surface "<<geoId<<" is the "<<mapItr->materialSurfaceNumber().value()
                  <<"-th. Upstream surface: "<<prevStateItr->geometryId());
          
          mapItr->setGx2fSystemIndex(prevStateItr->gx2fSystemIndex() + prevStateItr->nDim());
      } else {
        mapItr->setMaterialSurfaceNumber(0u);
        mapItr->setGx2fSystemIndex(eBoundSize);
      }
      /// Apply a sort
      std::ranges::sort(result.materialMap, std::less<>{});

      return Result<void>::success();
    }

    template <typename propagator_state_t, typename stepper_t,
              typename navigator_t, typename result_t>
    bool checkAbort(propagator_state_t& /*state*/, const stepper_t& /*stepper*/,
                    const navigator_t& /*navigator*/, const result_t& result,
                    const Logger& /*logger*/) const {
      return result.finished;
    }
  };

 public:
  /// Fit implementation
  ///
  /// @tparam source_link_iterator_t Iterator type used to pass source links
  /// @tparam track_container_t Type of the track container backend
  /// @tparam holder_t Type defining track container backend ownership
  ///
  /// @param it Begin iterator for the fittable uncalibrated measurements
  /// @param end End iterator for the fittable uncalibrated measurements
  /// @param sParameters The initial track parameters
  /// @param gx2fOptions Gx2FitterOptions steering the fit
  /// @param trackContainer Input track container storage to append into
  /// @note The input measurements are given in the form of @c SourceLink s.
  /// It's the calibrators job to turn them into calibrated measurements used in
  /// the fit.
  ///
  /// @return the output as an output track
  Result<typename track_container_t::TrackProxy> fit(
      const BoundTrackParameters& sParameters,
      Gx2FitterOptions<track_container_t>&& gx2fOptions,
      track_container_t& trackContainer) const {
    // Preprocess Measurements (SourceLinks -> map)
    // To be able to find measurements later, we put them into a map.
    // We need to copy input SourceLinks anyway, so the map can own them.
    ACTS_VERBOSE("Preparing " << gx2fOptions.measurements.size()
                              << " input measurements");
    std::unordered_map<const Surface*, SourceLink> inputMeasurements{};

    for (const SourceLink& sl : gx2fOptions.measurements) {
      inputMeasurements.try_emplace(gx2fOptions.extensions.surfaceAccessor(sl),
                                    sl);
    }

    
    
    /// Container holding the alignment uncertainties per volume
    Gx2AlignmentEffectsContainer alignmentUncertainties{*m_trackingGeometry, 
                                                        gx2fOptions.geoContext,
                                                        gx2fOptions.extensions.alignmentUpdator,
                                                        gx2fOptions.alignmentContext};

    for (Gx2AlignmentEffects& aeot : gx2fOptions.alignmentEffects) {
        alignmentUncertainties.append(std::move(aeot));
    }
    
    if (alignmentUncertainties.size() && !alignmentUncertainties.isValid()) {
      ACTS_WARNING("The fit is configured to run with AEOTs. But either the alignmentUpdator delegate is not connected"
                  <<", or there is no dedicated alignment context");
      return Result<typename track_container_t::TrackProxy>::failure(GlobalChiSquareFitterError::InvalidConfiguration);
    }

    using GX2FResult = typename GX2FActor::State;
    using Actors = Acts::ActorList<DefaultActor, GX2FActor>;

    using PropagatorOptions = typename propagator_t::template Options<Actors>;
    /// The fittedtrack parameters
    BoundTrackParameters params = sParameters;
    // Switches on the Jacobian transport during the iterations. The fitted
    // covariance is propagated to the states in the final propagation
    params.covariance() = BoundMatrix::Identity();

    double chi2sum = 0;
    double oldChi2sum = std::numeric_limits<double>::max();

    // We need to create a temporary track container. We create several times a
    // new track and delete it after updating the parameters. However, if we
    // would work on the externally provided track container, it would be
    // difficult to remove the correct track, if it contains more than one.
    TrackStateContainerBackend tempTrajectory{};
    typename track_container_t::TrackContainerBackend tempTrajBackend{};
    track_container_t trackContainerTemp{std::move(tempTrajBackend), std::move(tempTrajectory)};

#ifdef ACTIVATE_LATER
    if (gx2fOptions.doMultipleScattering) {
      trackContainerTemp.trackStateContainer().template addColumn<double>(s_gx2fThetaScatteringColumn);
      trackContainerTemp.trackStateContainer().template addColumn<double>(s_gx2fPhiScatteringColumn);
    }
    if (gx2fOptions.doEnergyLoss) {
      trackContainerTemp.trackStateContainer().template addColumn<double>(s_gx2fEnergyLossColumn);
    }
#endif
    trackContainerTemp.template addColumn<std::uint32_t>(s_gx2fnUpdateColumn);
    
    
    // Create an index of the 'tip' of the track stored in multitrajectory. It
    // is needed outside the update loop. It will be updated with each iteration
    // and used for the final track
    std::size_t tipIndex = kInvalid;

    // The materialMap stores for each visited surface their scattering
    // properties
    Gx2fMaterialMap_t materialMap;

    // This will be filled during the updates with the final covariance of the
    // track parameters.
    BoundMatrix fullCovariancePredicted = BoundMatrix::Identity();

    ACTS_VERBOSE("Initial parameters: " << params.parameters().transpose());

    /// Actual Fitting /////////////////////////////////////////////////////////
    ACTS_DEBUG("Start to iterate");

    // Iterate the fit and improve result. Abort after n steps or after
    // convergence.
    // nUpdate is initialized outside to save its state for the track.
    std::size_t nUpdate = 0;
    for (nUpdate = 0; nUpdate < gx2fOptions.nUpdateMax; ++nUpdate) {
      ACTS_DEBUG("nUpdate = " << nUpdate + 1 << "/" << gx2fOptions.nUpdateMax);

      // set up propagator and co
      PropagatorOptions propagatorOptions{gx2fOptions.propagatorPlainOptions};

      // Add the measurement surface as external surface to the navigator.
      // We will try to hit those surface by ignoring boundary checks.
      for (const auto& [surface, _] : inputMeasurements) {
        propagatorOptions.navigation.registerMeasurementSurface(*surface);
      }

      auto& gx2fActor = propagatorOptions.actor.template get<GX2FActor>();
      gx2fActor.inputMeasurements = &inputMeasurements;
      gx2fActor.options= &gx2fOptions;
      gx2fActor.doMaterial = gx2fOptions.includeMaterialInIter;
      gx2fActor.startParameters = &params;

      auto propagatorState = m_propagator.makeState(propagatorOptions);

      auto propagatorInitResult =
          m_propagator.initialize(propagatorState, params, nullptr);
      if (!propagatorInitResult.ok()) {
        ACTS_DEBUG("Propagation initialization failed: "
                   << propagatorInitResult.error());
        return propagatorInitResult.error();
      }

      auto& r = propagatorState.actor.template get<GX2FResult>();
      r.fittedStates = &trackContainerTemp.trackStateContainer();
      r.materialMap = std::move(materialMap);

      // Clear the track container. It could be more performant to update the
      // existing states, but this needs some more thinking.
      trackContainerTemp.clear();

      // Run the fitter
      auto propagationResult = m_propagator.propagate(propagatorState);

      if (!propagationResult.ok()) {
        ACTS_DEBUG("Propagation failed: " << propagationResult.error());
        return propagationResult.error();
      }

      // TODO Improve Propagator + Actor [allocate before loop], rewrite
      // makeMeasurements
      GX2FResult gx2fResult = std::move(r);
      /// Move back the material map
      materialMap = std::move(gx2fResult.materialMap);

      auto track = trackContainerTemp.makeTrack();
      tipIndex = gx2fResult.lastMeasurementIndex;

      // It could happen, that no measurements were found. Then the track would
      // be empty and the following operations would be invalid. Usually, this
      // only happens during the first iteration, due to bad initial parameters.
      if (tipIndex == kInvalid) {
        ACTS_INFO("Did not find any measurements in nUpdate "
                  << nUpdate + 1 << "/" << gx2fOptions.nUpdateMax);
        return GlobalChiSquareFitterError::NotEnoughMeasurements;
      }

      track.tipIndex() = tipIndex;
      track.linkForward();
      track.parameters() = params.parameters();
      track.covariance() = fullCovariancePredicted;
      track.setReferenceSurface(params.referenceSurface().getSharedPtr());

      // Let the user decide whether the track of this iteration is
      // acceptable to continue the fit
      using ConstTrackProxy = typename track_container_t::ConstTrackProxy;
      if (gx2fOptions.extensions.abortChecker(gx2fOptions.calibrationContext, 
                                               ConstTrackProxy{track})) {
        ACTS_DEBUG("Abort fit as requested by client in nUpdate "
                   << nUpdate + 1 << "/" << gx2fOptions.nUpdateMax);
        return GlobalChiSquareFitterError::FitAbortedByChecker;
      }
      // Erase the invalid material states
      {
        auto [begin, end] = std::ranges::remove_if(materialMap,[](const Gx2fMaterialProperties& mat) {
                                                      return !mat.isValid();
                                                  });
        materialMap.erase(begin,end);
      }
      // System that we fill with the information gathered by the actor and
      // evaluate later
      Gx2fSystem extendedSystem{materialMap.empty() ?
                                static_cast<std::size_t>(eBoundSize) : materialMap.back().gx2fSystemIndex() +
                                                                       materialMap.back().nDim()};
      
      fillGx2fSystem(extendedSystem, track, materialMap,
                     gx2fOptions.extensions.outlierFinder,
                     alignmentUncertainties, logger());

      chi2sum = extendedSystem.chi2();

      // This check takes into account the evaluated dimensions of the
      // measurements. To fit, we need at least NDF+1 measurements. However, we
      // count n-dimensional measurements for n measurements, reducing the
      // effective number of needed measurements. We might encounter the case,
      // where we cannot use some (parts of a) measurements, maybe if we do not
      // support that kind of measurement. This is also taken into account here.
      // We skip the check during the first iteration, since we cannot guarantee
      // to hit all/enough measurement surfaces with the initial parameter
      // guess.
      // We skip the check during the first iteration, since we cannot guarantee
      // to hit all/enough measurement surfaces with the initial parameter
      // guess.
      if ((nUpdate > 0) && !extendedSystem.isWellDefined()) {
        ACTS_INFO("Not enough measurements. Require "
                  << extendedSystem.findRequiredNdf() + 1 << ", but only "
                  << extendedSystem.ndf() << " could be used.");
        return GlobalChiSquareFitterError::NotEnoughMeasurements;
      }

      Eigen::VectorXd deltaParamsExtended =
          computeGx2fDeltaParams(extendedSystem);

      ACTS_VERBOSE("aMatrix:\n"
                   << extendedSystem.aMatrix() << "\n"
                   << "bVector:\n"
                   << extendedSystem.bVector() << "\n"
                   << "deltaParamsExtended:\n"
                   << deltaParamsExtended << "\n"
                   << "oldChi2sum = " << oldChi2sum << "\n"
                   << "chi2sum = " << extendedSystem.chi2());

      if (nUpdate > 0){
        const double redChi2 = extendedSystem.chi2() / std::max(extendedSystem.ndf(), 1ul);
        if (redChi2 < gx2fOptions.goodChi2 || 
            std::abs(extendedSystem.chi2() / oldChi2sum - 1) < gx2fOptions.relChi2changeCutOff) {
          ACTS_DEBUG("Abort with relChi2changeCutOff after "
                     << nUpdate + 1 << "/" << gx2fOptions.nUpdateMax
                     << " iterations.");
          updateGx2fCovarianceParams(fullCovariancePredicted, extendedSystem);
          break;
        }
      }

      if (extendedSystem.chi2() > oldChi2sum + 1e-5) {
        ACTS_DEBUG("chi2 not converging monotonically in update " << nUpdate);
      }

      // If this is the final iteration, update the covariance and break.
      // Otherwise, we would update the scattering angles too much.
      if (nUpdate == gx2fOptions.nUpdateMax - 1) {
        // Since currently most of our tracks converge in 4-5 updates, we want
        // to set nUpdateMax higher than that to guarantee convergence for most
        // tracks. In cases, where we set a smaller nUpdateMax, it's because we
        // want to investigate the behaviour of the fitter before it converges,
        // like in some unit-tests.
        if (gx2fOptions.nUpdateMax > 5) {
          ACTS_DEBUG("Did not converge in " << gx2fOptions.nUpdateMax
                                           << " updates.");
          return GlobalChiSquareFitterError::DidNotConverge;
        }

        updateGx2fCovarianceParams(fullCovariancePredicted, extendedSystem);
        break;
      }

      updateGx2fParams(params, materialMap, deltaParamsExtended);
      ACTS_VERBOSE("Updated parameters: " << params.parameters().transpose());

      for (Gx2fMaterialProperties& material: materialMap){
        material.resetMaterialSurfaceNumber();
      }

      oldChi2sum = extendedSystem.chi2();
    }
    ACTS_DEBUG("Iterations finished");
    ACTS_VERBOSE("Final parameters: " << params.parameters().transpose());
    ACTS_VERBOSE("Final scattering angles and energy loss:");
    for (const auto& value : materialMap) {
      if (!value.isValid()) {
        continue;
      }
      ACTS_VERBOSE("    ( " << value.deltaTheta() << " | " << value.deltaPhi()
                            << "|" << value.lostEnergy() << " )");
    }
    /// Finish Fitting /////////////////////////////////////////////////////////

    /// Actual MATERIAL Fitting ////////////////////////////////////////////////
    if (!gx2fOptions.includeMaterialInIter &&
        (gx2fOptions.doEnergyLoss || gx2fOptions.doMultipleScattering)) {
      ACTS_DEBUG("Start to evaluate material");

      // Set up the propagator
      PropagatorOptions propagatorOptions{gx2fOptions.propagatorPlainOptions};

      // Add the measurement surface as external surface to the navigator.
      // We will try to hit those surface by ignoring boundary checks.
      for (const auto& [surface, _] : inputMeasurements) {
        propagatorOptions.navigation.registerMeasurementSurface(*surface);
      }

      auto& gx2fActor = propagatorOptions.actor.template get<GX2FActor>();
      gx2fActor.inputMeasurements = &inputMeasurements;
      gx2fActor.doMaterial = true;
      gx2fActor.options = &gx2fOptions;
      gx2fActor.startParameters = &params;
     

      auto propagatorState = m_propagator.makeState(propagatorOptions);

      auto propagatorInitResult =
          m_propagator.initialize(propagatorState, params, nullptr);
      if (!propagatorInitResult.ok()) {
        ACTS_DEBUG("Propagation initialization failed: "
                   << propagatorInitResult.error());
        return propagatorInitResult.error();
      }

      auto& r = propagatorState.actor.template get<GX2FResult>();
      r.fittedStates = &trackContainerTemp.trackStateContainer();
      r.materialMap = std::move(materialMap);

      // Clear the track container. It could be more performant to update the
      // existing states, but this needs some more thinking.
      trackContainerTemp.clear();

      // Run the fitter
      auto propagationResult = m_propagator.propagate(propagatorState);

      if (!propagationResult.ok()) {
        ACTS_DEBUG("Propagation failed: " << propagationResult.error());
        return propagationResult.error();
      }

      // TODO Improve Propagator + Actor [allocate before loop], rewrite
      // makeMeasurements
      GX2FResult gx2fResult = std::move(r);
      materialMap = std::move(gx2fResult.materialMap);
      auto track = trackContainerTemp.makeTrack();
      tipIndex = gx2fResult.lastMeasurementIndex;

      // It could happen, that no measurements were found. Then the track would
      // be empty and the following operations would be invalid. Usually, this
      // only happens during the first iteration, due to bad initial parameters.
      if (tipIndex == kInvalid) {
        ACTS_INFO("Did not find any measurements in material fit.");
        return GlobalChiSquareFitterError::NotEnoughMeasurements;
      }

      track.tipIndex() = tipIndex;
      track.linkForward();

      // System that we fill with the information gathered by the actor and
      // evaluate later
      Gx2fSystem extendedSystem{materialMap.empty() ?
                                static_cast<std::size_t>(eBoundSize) : materialMap.back().gx2fSystemIndex() +
                                                                   materialMap.back().nDim()};

      fillGx2fSystem(extendedSystem, track, materialMap,
                     gx2fOptions.extensions.outlierFinder,
                     alignmentUncertainties, logger());

      chi2sum = extendedSystem.chi2();

      // This check takes into account the evaluated dimensions of the
      // measurements. To fit, we need at least NDF+1 measurements. However, we
      // count n-dimensional measurements for n measurements, reducing the
      // effective number of needed measurements. We might encounter the case,
      // where we cannot use some (parts of a) measurements, maybe if we do not
      // support that kind of measurement. This is also taken into account here.
      // We skip the check during the first iteration, since we cannot guarantee
      // to hit all/enough measurement surfaces with the initial parameter
      // guess.
      if ((nUpdate > 0) && !extendedSystem.isWellDefined()) {
        ACTS_INFO("Not enough measurements. Require "
                  << extendedSystem.findRequiredNdf() + 1 << ", but only "
                  << extendedSystem.ndf() << " could be used.");
        return GlobalChiSquareFitterError::NotEnoughMeasurements;
      }

      Eigen::VectorXd deltaParamsExtended =
          computeGx2fDeltaParams(extendedSystem);

      ACTS_VERBOSE("aMatrix:\n"
                   << extendedSystem.aMatrix() << "\n"
                   << "bVector:\n"
                   << extendedSystem.bVector() << "\n"
                   << "deltaParamsExtended:\n"
                   << deltaParamsExtended << "\n"
                   << "oldChi2sum = " << oldChi2sum << "\n"
                   << "chi2sum = " << extendedSystem.chi2());

      chi2sum = extendedSystem.chi2();

      updateGx2fParams(params, materialMap, deltaParamsExtended);
      ACTS_VERBOSE("Updated parameters: " << params.parameters().transpose());

      updateGx2fCovarianceParams(fullCovariancePredicted, extendedSystem);

      ACTS_DEBUG("Finished to evaluate material");
      ACTS_VERBOSE("Final parameters after material: "
                   << params.parameters().transpose());
      /// Finish MATERIAL Fitting
      /// ////////////////////////////////////////////////

      ACTS_VERBOSE("Final scattering angles and energy loss:");
      for (const auto&  value : materialMap) {
        if (!value.isValid()) {
          continue;
        }
        ACTS_VERBOSE("    ( " << value.deltaTheta() << " | " << value.deltaPhi()
                              << "|" << value.lostEnergy() << " )");
      }
    }
    ACTS_VERBOSE("Final covariance:\n" << fullCovariancePredicted);

    // Propagate again with the fitted covariance, such that the track states have both the params and covariance correctly set
    if (gx2fOptions.nUpdateMax > 0) {
      ACTS_DEBUG("Propagate with the final covariance.");
      params.covariance() = fullCovariancePredicted;

      // Per-state chi2 and outlier decisions of the last iteration, re-applied to the new states
      std::unordered_map<const Surface*, std::pair<double, bool>> measStates{};
      trackContainerTemp.trackStateContainer().visitBackwards(
          tipIndex, [&measStates](const auto& state) {
            if (state.typeFlags().hasMeasurement()) {
              measStates.try_emplace(&state.referenceSurface(), state.chi2(),
                                     state.typeFlags().isOutlier());
            }
          });

      PropagatorOptions propagatorOptions{gx2fOptions.propagatorPlainOptions};
      for (const auto& [surface, _] : inputMeasurements) {
        propagatorOptions.navigation.registerMeasurementSurface(*surface);
      }

      auto& gx2fActor = propagatorOptions.actor.template get<GX2FActor>();
      gx2fActor.inputMeasurements = &inputMeasurements;
      gx2fActor.options = &gx2fOptions;
      // Material map frozen: the fitted scattering angles and energy loss are
      // applied as in the last iteration, without a new estimate
      gx2fActor.doMaterial = false;
      gx2fActor.startParameters = &params;

      auto propagatorState = m_propagator.makeState(propagatorOptions);

      auto propagatorInitResult =
          m_propagator.initialize(propagatorState, params, nullptr);
      if (!propagatorInitResult.ok()) {
        ACTS_DEBUG("Propagation initialization failed: "
                   << propagatorInitResult.error());
        return propagatorInitResult.error();
      }

      auto& r = propagatorState.actor.template get<GX2FResult>();
      r.fittedStates = &trackContainerTemp.trackStateContainer();
      r.materialMap = std::move(materialMap);

      trackContainerTemp.clear();

      auto propagationResult = m_propagator.propagate(propagatorState);
      if (!propagationResult.ok()) {
        ACTS_DEBUG("Propagation failed: " << propagationResult.error());
        return propagationResult.error();
      }

      GX2FResult gx2fResult = std::move(r);
      materialMap = std::move(gx2fResult.materialMap);

      if (tipIndex != gx2fResult.lastMeasurementIndex) {
        ACTS_DEBUG("Final propagation did not reach the same measurements.");
        tipIndex = gx2fResult.lastMeasurementIndex;
        if (tipIndex == kInvalid) {
          ACTS_DEBUG("Did not find any measurements in the final propagation.");
          return GlobalChiSquareFitterError::NotEnoughMeasurements;
        }
      }
      trackContainerTemp.trackStateContainer().applyBackwards(
          tipIndex, [&measStates](auto state) {
            if (!state.typeFlags().hasMeasurement()) {
              return;
            }
            if (auto it = measStates.find(&state.referenceSurface()); it != measStates.end()) {
              state.chi2() = it->second.first;
              if (it->second.second) {
                state.typeFlags().setIsOutlier(true);
              }
            }
          });
    }

    // Prepare track for return on the temporary container
    {
      auto track = trackContainerTemp.makeTrack();
      track.tipIndex() = tipIndex;
      track.parameters() = params.parameters();
      track.covariance() = fullCovariancePredicted;
      track.setReferenceSurface(params.referenceSurface().getSharedPtr());
      ACTS_DEBUG("Add nUpdate to track");
      track.template component<std::uint32_t>(s_gx2fnUpdateColumn) = nUpdate;
      // TODO write test for calculateTrackQuantities
      calculateTrackQuantities(track);

      // Set the chi2sum for the track summary manually, since we don't calculate
      // it for each state
      track.chi2() = chi2sum;

      track.linkForward();
    }
    ACTS_DEBUG("Copy track to the output. Tracks in temporary container "
            <<trackContainerTemp.size());
    trackContainer.ensureDynamicColumns(trackContainerTemp);
    auto track  = trackContainer.makeTrack();

    track.copyFrom(trackContainerTemp.getTrack(trackContainerTemp.size() - 1u));
    
    ACTS_DEBUG("Fit completed");
    // Return the converted Track
    return track;
  }
};

/// @}

}
#endif
