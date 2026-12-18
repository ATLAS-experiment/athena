/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONTRACKFINDINGTOOLS_FITTERTOOL_H
#define MUONTRACKFINDINGTOOLS_FITTERTOOL_H


#include "GeoPrimitives/GeoPrimitives.h"
///

#include "AthenaBaseComps/AthAlgTool.h"
#include "ActsToolInterfaces/IFitterTool.h"
#include "ActsGeometryInterfaces/ITrackingGeometrySvc.h"
#include "MuonRecToolInterfacesR4/ISpacePointCalibrator.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "MuonRecToolInterfacesR4/ITrackSummaryTool.h"

#include "ActsCalibrators/xAODUncalibMeasSurfAcc.h"
#include "ActsCalibrators/xAODUncalibMeasCalibrator.h"
#include "ActsEvent/ContextUtility.h"
#include "ActsEvent/ParticleHypothesisEncoding.h"
// ACTS
#include "Acts/EventData/BoundTrackParameters.hpp"
#include "Acts/EventData/VectorTrackContainer.hpp"
#include "Acts/Geometry/GeometryIdentifier.hpp"
#include "Acts/Propagator/Navigator.hpp"
#include "Acts/Propagator/Propagator.hpp"
#include "Acts/Propagator/StraightLineStepper.hpp"
#include "Acts/Propagator/EigenStepper.hpp"
#include "Acts/Definitions/Units.hpp"

////
#include "MuonTrackFindingTools/Chi2Fitter.h"

namespace MuonR4 {
using namespace Acts::UnitLiterals;

    class FitterTool : public extends<AthAlgTool, ActsTrk::IFitterTool> {
        public:
            using base_class::base_class;
            virtual StatusCode initialize() override final;
            /** @copydoc ActsTrk::IFitterTool::fit */
            virtual std::unique_ptr<ActsTrk::MutableTrackContainer> 
                    fit(const ActsTrk::Seed &seed,
                        const Acts::BoundTrackParameters& initialParams,
                        const Acts::GeometryContext& tgContext,
                        const Acts::MagneticFieldContext& mfContext,
                        const Acts::CalibrationContext& calContext,
                        const Acts::Surface& targetSurface) const override final;

             /** @copydoc ActsTrk::IFitterTool::fit */
            virtual std::unique_ptr<ActsTrk::MutableTrackContainer > 
                    fit(const std::vector<const xAOD::UncalibratedMeasurement* > & measList,
                        const Acts::BoundTrackParameters& initialParams,
                        const Acts::GeometryContext& tgContext,
                        const Acts::MagneticFieldContext& mfContext,
                        const Acts::CalibrationContext& calContext,
                        const Acts::Surface* targetSurface = nullptr) const override final;
            /** @copydoc ActsTrk::IFitterTool::fit */
            virtual std::unique_ptr<ActsTrk::MutableTrackContainer > 
                    fit(const std::vector<Acts::SourceLink>& sourceLinks,
                        const Acts::BoundTrackParameters& initialParams,
                        const Acts::GeometryContext& tgContext,
                        const Acts::MagneticFieldContext& mfContext,
                        const Acts::CalibrationContext& calContext,
                        const Acts::Surface* targetSurface = nullptr) const override final;
            /** @copydoc ActsTrk::IFitterTool::fit */
            virtual StatusCode fit(const EventContext& ctx,
                                   const ActsTrk::TrackContainer::ConstTrackProxy& track,          
                                   ActsTrk::MutableTrackContainer& trackContainer,
	                               const Acts::PerigeeSurface& pSurface) const override final;
            
            /** @brief Abrivation for the straight line propagator */
            using StraightPropagator_t = Acts::Propagator<Acts::StraightLineStepper, Acts::Navigator>;
            /** @brief Abrivation for the curved standard propagator */
            using CurvedPropagator_t = Acts::Propagator<Acts::EigenStepper<>, Acts::Navigator>;
            /** @brief Abrivation of the fitter using the straight line propagator  */
            using StraightFitter_t = MuonExperimental::Gx2Fitter<StraightPropagator_t, ActsTrk::MutableTrackContainer>;
            /** @brief Abrivation of the fitter using the curved line propagator */
            using CurvedFitter_t = MuonExperimental::Gx2Fitter<CurvedPropagator_t, ActsTrk::MutableTrackContainer>;

            /** @brief Abbrivation of the configuration to launch the fit  */
            using Gx2FitterOptions_t = MuonExperimental::Gx2FitterOptions<ActsTrk::MutableTrackContainer>;
            /** @brief Abbrivation of the fitter extensions */
            using Gx2FitterExtension_t = MuonExperimental::Gx2FitterExtensions<ActsTrk::MutableTrackContainer>;
        private:
            /** @brief Abort delegate: returns true if all muon hits entering the fit
             *         originate from a single muon station
             *  @param track: Track created in the current fit iteration */
            bool abortSingleStation(const Acts::CalibrationContext& calContext,
                                    const ActsTrk::MutableTrackContainer::ConstTrackProxy trajectory) const;
            /** @brief Produce a string to print a list of source links in term of identifiers and 
             *         surface boundaries / positions
             *  @param calContext: The calibration context carring the event context
             *  @param sourceLinks: List of measurements to be printed */
            std::string print(const Acts::CalibrationContext& calContext,
                              std::span<const Acts::SourceLink> sourceLinks) const;
            /** @brief Produce a string to print a track to screen including the track states
              * @param calContext: The calibration context carring the event context
              * @param trajectory: The track to be printed */
            template <Acts::TrackProxyConcept Proxy_t>
            std::string print(const Acts::CalibrationContext& calContext,
                              const Proxy_t& trajectory) const;

            /** @brief Do the straight line fit  */
            Gaudi::Property<bool> m_doStraightLineFit{this, "doStraightLine", false};
            /** @brief How ,many steps to go */
            Gaudi::Property<unsigned> m_doMaxSteps{this, "maxSteps", 1000000 };
            /** @brief How many surfaces to try */
            Gaudi::Property<unsigned> m_maxSurfaces{this, "maxSurfaces", 10000};
            /** @brief How many iterations to use in the fit */
            Gaudi::Property<unsigned> m_maxIter{this, "nIterMax" , 250};
            /** @brief Do energy loss modelling in the fit */
            Gaudi::Property<bool> m_doEnergyLoss{this, "doEnergyLoss" , false};
            /** @brief Increase the nuissances by introducing scattering angles */
            Gaudi::Property<bool> m_doScattering{this, "doScattering" , false};
            /** @brief Define the minimal momentum that can be fitted */
            Gaudi::Property<double> m_momentumCutOff{this, "momentumCutOff", 50._MeV};
            /** @brief The maximum length that the propagator is allowed to run  */
            Gaudi::Property<double> m_maxPathLength{this, "maxPathLength", 100._m};
            /** @brief Define the minimal step-size that the propagator can take */
            Gaudi::Property<double> m_minStepSize{this, "minStepSize", 10._um};
            /** @brief Maximum number of attempts that the propagator is allowed to 
             *         flicker the directions to approach a surface */
            Gaudi::Property<unsigned> m_maxSurfFlicker{this, "maxSurfaceFlicker", 50};
            /** @brief Cutoff on the reduced chi2 to accept the fit as converged */
            Gaudi::Property<double> m_redChiSqCutOff{this, "redChiSqCutOff", 0.1};
            /** @brief Convergence criterion on the relative change in chi2 */
            Gaudi::Property<double> m_relChiSqConvergence{this, "relChiSqConvergence" , 1.e-3};
            /** @brief Minimal E loss that needs to be accumulated at a surface*/
            Gaudi::Property<double> m_eLossCutOff{this, "eLossCutOff", 50._MeV};
            /** @brief Scale factor translating the mean radiative energy loss into its uncertainty */
            Gaudi::Property<double> m_radSigmaScale{this, "radiativeSigmaScale", 1.};
            /** @brief Measurement outlier cut */
            Gaudi::Property<double> m_measStartOutlierCut{this, "IntialOutlierCut", 50.};
            /** @brief Maximum outlier cut */
            Gaudi::Property<double> m_measOutlierCut{this, "OutlierCut", 5.};
            /** @brief How many fitter iterations is no outier rejection applied  */
            Gaudi::Property<unsigned> m_skipOutlieIter{this, "skipOutlierInIterations", 2};
            /** @brief Do alignment effect on track */
            Gaudi::Property<bool> m_doAEOT{this, "doAlignmentEffectsOnTrack", false};
            /** @brief Utility to fetch the geometry, magnetic field and calibration context in the event */
            ActsTrk::ContextUtility m_ctxProvider{this};
            /** @brief Tracking geometry service */
            ServiceHandle<ActsTrk::ITrackingGeometrySvc> m_trackingGeometrySvc{this, "TrackingGeometrySvc", 
                                                                                "ActsTrackingGeometrySvc"};
            /** @brief Muon id helper service */
            ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "IdHelperSvc",  "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
            /** @brief Tool handle to the track summary tool to check for single station tracks */
            ToolHandle<MuonR4::ITrackSummaryTool> m_summaryTool{this, "SummaryTool" , ""};

            /** @brief Abort the fit if the hits of an iteration stem from a single muon station */
            Gaudi::Property<bool> m_abortSingleStation{this, "abortOnSingleStation", true};
            /** @brief Tool handle to calibrate the muon measurmeents */
            ToolHandle<MuonR4::ISpacePointCalibrator> m_muonCalibrator{this, "MuonCalibrationTool", ""};
            
            /** @brief Surface accessor delegate for xAOD::UncalibratedMeasurement objects */
            ActsTrk::detail::xAODUncalibMeasSurfAcc m_unalibMeasSurfAcc{};
            /** @brief Calibrator for the uncalibrated xAOD::UnCalibratedMeasurement objects */
            ActsTrk::detail::xAODUncalibMeasCalibrator m_uncalibMeasCalibrator{};
            /** @brief Configured extension to connect the calibrator and the surface accessor*/
            Gx2FitterExtension_t m_extensions{};
            /** @brief Specify the fitter type to be used (Curved or Straight line fit) */
            using Fitter_t = std::variant<std::monostate, StraightFitter_t, CurvedFitter_t>;
            Fitter_t m_fitter{};

            /// The ACTS logger instance
            std::unique_ptr<const Acts::Logger> m_logger{};

    };
}
#endif
