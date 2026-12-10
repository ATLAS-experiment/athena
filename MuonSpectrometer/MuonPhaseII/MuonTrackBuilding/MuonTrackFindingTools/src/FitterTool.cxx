/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "FitterTool.h"

#include "MuonTrackEvent/TrackingHelpers.h"
#include "GeoModelKernel/throwExcept.h"
#include "GeoPrimitives/GeoPrimitivesToStringConverter.h"
#include "MuonReadoutGeometryR4/MuonDetectorDefs.h"
#include "ActsCalibrators/xAODUncalibMeasCalibrator.h"
#include "xAODMuonPrepData/UtilFunctions.h"
#include "xAODMuonPrepData/MdtDriftCircle.h"
#include "ActsGeometry/ATLASMagneticFieldWrapper.h"
#include "ActsEvent/TrackContainerUtils.h"
#include "ActsInterop/Logger.h"

#include <unordered_map>

using namespace ActsTrk::detail;
using ConstTrackStateProxy = ActsTrk::MutableTrackContainer::ConstTrackStateProxy;
using TrackStateProxy = ActsTrk::MutableTrackContainer::TrackStateProxy;



namespace MuonR4 {
    namespace detail {
        /** @brief Helper calibrator struct that dynamically updates the drift sign of the
         *         Mdt drift circle from the i-th iteration onwards using the predicted 
         *         trajectory instead of keeping their sign fixed from the fitted segment. */
        struct Calibrator {
            /** @brief Configuration object */
            struct Config {
                 /** @brief Pointer to the logging object. Recycle the mother's logger
                 *         to avoid allocations and synchronizations with the MessageSvc */
                const Acts::Logger* logger{nullptr};
                /** @brief upstream calibrator */
                const ActsTrk::detail::xAODUncalibMeasCalibrator* calibrator{nullptr};
                /** @brief Number of the first iterations until which the 
                 *         drift signs are not updated with the sign of the 
                 *         predicted trajectory */
                unsigned iterCounter{1u};
            };
            /** @copydoc ActsTrk::detail::xAODUncalibMeasCalibrator::calibrate */
            void calibrate(const Acts::GeometryContext& tgContext,
                           const Acts::CalibrationContext& calContext,
                           const Acts::SourceLink& sl,
                           const TrackStateProxy trackState) const {
                assert(m_cfg.calibrator != nullptr);
                const xAOD::UncalibratedMeasurement* meas{m_cfg.calibrator->unpack(sl)};
                if (meas->type() == xAOD::UncalibMeasType::MdtDriftCircleType &&
                    m_measCounter[meas]++ >= m_cfg.iterCounter) {
                    static const SG::Decorator<int> dec_trackSign{"segmentFitDriftSign"};
                    const auto* mdt = static_cast<const xAOD::MdtDriftCircle*>(meas);
                    ACTS_VERBOSE(__func__<<"() "<<__LINE__<<" - Drift radius "<<mdt->driftRadius()<<", "
                                <<mdt->readoutElement()->idHelperSvc()->toString(mdt->identify())
                                <<", current sign: "<<dec_trackSign(*mdt)<<", updated sign: "
                                <<std::copysign(1.f, trackState.parameters()[Acts::eBoundLoc0]));
                    dec_trackSign(*meas) = std::copysign(1.f, trackState.parameters()[Acts::eBoundLoc0]);
                }
                m_cfg.calibrator->calibrate(tgContext, calContext, sl, trackState);
            }

            explicit Calibrator(Config&& cfg): m_cfg{std::move(cfg)} {}
            private:
                Config m_cfg{};
                mutable std::unordered_map<const xAOD::UncalibratedMeasurement*,
                                          unsigned> m_measCounter ATLAS_THREAD_SAFE{};
                /** @brief the logging object */
                const Acts::Logger& logger() const { 
                    assert(m_cfg.logger != nullptr);
                    return *m_cfg.logger;
                }
        };

        /** @brief Helper struct to define an outlier finder. The chi2 on the first few
         *         iterations might be to large in order to kill outlier hits from the 
         *         beginning. Therefore, ignore the outlier removal procedure in the first
         *         few iterations */
        struct OutlierFinder{
            /** @brief Configuration object */
            struct Config {
                /** @brief Pointer to the logging object. Recycle the mother's logger
                 *         to avoid allocations and synchronizations with the MessageSvc */
                const Acts::Logger* logger{nullptr};
                /** @brief Maximum contribution of a particular hit to the overall chi2 */
                double maxPullChi2{50.};
                /** @brief Number of first iterations in which the outlier finder is 
                 *         not yet active */
                unsigned iterCounter{2u};
            };
            explicit OutlierFinder(Config&& cfg): m_cfg{std::move(cfg)} {}

            bool isOutlier(TrackStateProxy trackState) const {
                if (m_measCounter[trackState.referenceSurface().geometryId()]++ < m_cfg.iterCounter){
                    return false;
                }
                ACTS_VERBOSE(__func__<<"() "<<__LINE__<<" - track state"<<trackState.referenceSurface().geometryId()
                                  <<", chi2: "<<trackState.chi2());
                return trackState.chi2() >= m_cfg.maxPullChi2;
            }
            private:
                Config m_cfg{};
                /** @brief Logging object */
                const Acts::Logger& logger() const { 
                    assert (m_cfg.logger != nullptr);
                    return *m_cfg.logger; 
                }
                /** @brief Count how many times the measurement have been shown to the
                 *         OutlierFinder. Mutable due to enforcements with the Fitter's
                 *         delegate interface but thread safe as there's a fresh instance
                 *         per each fit*/
                mutable std::unordered_map<Acts::GeometryIdentifier, 
                                           unsigned> m_measCounter ATLAS_THREAD_SAFE{};
        };
    }


    std::string FitterTool::print(const Acts::CalibrationContext& calContext,
                                    std::span<const Acts::SourceLink> sourceLinks) const {
        std::stringstream sstr{};
        const EventContext& ctx{*calContext.get<const EventContext*>()};
        const Acts::GeometryContext tgContext = m_ctxProvider.getGeometryContext(ctx);
        for (const auto& sl : sourceLinks) {
            const xAOD::UncalibratedMeasurement* m = xAODUncalibMeasCalibrator::unpack(sl);
            const Acts::Surface& s{*m_unalibMeasSurfAcc.get(m)};
            sstr<<"  -- "<<m_idHelperSvc->toString(xAOD::identify(m))<<", dimensions: "<<m->numDimensions()
                <<", @"<<Amg::toString(s.localToGlobalTransform(tgContext))<<", "<<s.bounds()<<"\n";
        }
        return sstr.str(); 
    }
    template <Acts::TrackProxyConcept Proxy_t>
        std::string FitterTool::print(const Acts::CalibrationContext& calContext,
                                      const Proxy_t& trajectory) const {
        const EventContext& ctx{*calContext.get<const EventContext*>()};
        const Acts::GeometryContext tgContext = m_ctxProvider.getGeometryContext(ctx);
        std::stringstream sstr{};
        auto refPars = trajectory.createParametersAtReference();
        sstr<<"Track parameters "<<refPars<<", momentum: "<<refPars.absoluteMomentum()<<"\n";
        for (const auto state : trajectory.trackStates()) {
            auto stateFlags = state.typeFlags();
            sstr<<" --- "<<state.referenceSurface().geometryId()<<", material: "<<(stateFlags.hasMaterial() ? "yay" : "nay")
                         <<", measurement: "<<(stateFlags.hasMeasurement() ? "yay" : "nay")
                         <<", outlier: "<<(stateFlags.isOutlier() ? "yay" : "nay")
                         <<", hole: "<<(stateFlags.isHole() ? "yay": "nay");
            if (state.hasUncalibratedSourceLink()) {
                const xAOD::UncalibratedMeasurement* m = m_uncalibMeasCalibrator.unpack(state.getUncalibratedSourceLink());
                sstr<<", "<<m_idHelperSvc->toString(xAOD::identify(m));
                sstr<<", chi2: "<<state.chi2();
                sstr<<", @"<<Amg::toString(m_unalibMeasSurfAcc.get(m)->localToGlobalTransform(tgContext));
            }
            sstr<<"\n";
        }
        return sstr.str();
    }
    StatusCode FitterTool::initialize() {
        ATH_CHECK(m_trackingGeometrySvc.retrieve());
        ATH_CHECK(m_idHelperSvc.retrieve());
        ATH_CHECK(m_ctxProvider.initialize());
        ATH_CHECK(m_muonCalibrator.retrieve());
        ATH_CHECK(m_summaryTool.retrieve());
        m_unalibMeasSurfAcc = xAODUncalibMeasSurfAcc{m_trackingGeometrySvc.get()};
        for (const xAOD::UncalibMeasType type : xAOD::muonMeasurementTypes()) {
            m_uncalibMeasCalibrator.connect<&MuonR4::ISpacePointCalibrator::calibrateSourceLink>(type, m_muonCalibrator.get());
        }
        for (const xAOD::UncalibMeasType type : {xAOD::UncalibMeasType::PixelClusterType,
                                                 xAOD::UncalibMeasType::StripClusterType,
                                                 xAOD::UncalibMeasType::HGTDClusterType}) {
            m_uncalibMeasCalibrator.connect<&xAODUncalibMeasCalibrator::passThrough>(type, &m_uncalibMeasCalibrator);
        }
        
        m_extensions.surfaceAccessor.connect<&xAODUncalibMeasSurfAcc::operator()>(&m_unalibMeasSurfAcc);
        m_extensions.calibrator.connect<&xAODUncalibMeasCalibrator::calibrate>(&m_uncalibMeasCalibrator);
        if (m_abortSingleStation) {
            m_extensions.abortChecker.connect<&FitterTool::abortSingleStation>(this);
        }

        m_logger = makeActsAthenaLogger(this, "MuonTrackFit");

        Acts::Navigator::Config navConfig{m_trackingGeometrySvc->trackingGeometry()};
        Acts::Navigator navigator(std::move(navConfig), m_logger->cloneWithSuffix("Navigator"));
        if (!m_doStraightLineFit) {
            CurvedPropagator_t::Stepper stepper{std::make_shared<ATLASMagneticFieldWrapper>()};
            CurvedPropagator_t propagator{std::move(stepper), 
                                         std::move(navigator), m_logger->cloneWithSuffix("Prop")};
            m_fitter = CurvedFitter_t{std::move(propagator), m_logger->cloneWithSuffix("Fitter")};
        } else {
           StraightPropagator_t propagator{Acts::StraightLineStepper{}, 
                                            std::move(navigator), m_logger->cloneWithSuffix("Prop")};
            m_fitter = StraightFitter_t{std::move(propagator), m_logger->cloneWithSuffix("Fitter")};
        }
        return StatusCode::SUCCESS;
    }
    StatusCode FitterTool::fit(const EventContext& /*ctx*/,
                               const ActsTrk::TrackContainer::ConstTrackProxy& /*track*/,          
                               ActsTrk::MutableTrackContainer& /*trackContainer*/,
	                           const Acts::PerigeeSurface& /*pSurface*/) const {
        ATH_MSG_ERROR(__func__<<"() "<<__LINE__<<" - The method is not implemented");
        return StatusCode::FAILURE;
    }
    std::unique_ptr<ActsTrk::MutableTrackContainer> 
        FitterTool::fit(const ActsTrk::Seed & /*seed*/,
                        const Acts::BoundTrackParameters&/* initialParams*/,
                        const Acts::GeometryContext& /*tgContext*/,
                        const Acts::MagneticFieldContext& /*mfContext*/,
                        const Acts::CalibrationContext& /*calContext*/,
                        const Acts::Surface& /*targetSurface*/) const {
        THROW_EXCEPTION("Method is not implemented");
        return nullptr;
    }
    std::unique_ptr<ActsTrk::MutableTrackContainer> 
        FitterTool::fit(const std::vector<const xAOD::UncalibratedMeasurement* > & measList,
                        const Acts::BoundTrackParameters& initialParams,
                        const Acts::GeometryContext& tgContext,
                        const Acts::MagneticFieldContext& mfContext,
                        const Acts::CalibrationContext& calContext,
                        const Acts::Surface* targetSurface) const {
        std::vector<Acts::SourceLink> sourceLinks{};
        std::ranges::transform(measList, std::back_inserter(sourceLinks),
                               [](const xAOD::UncalibratedMeasurement* m ){
                                    return xAODUncalibMeasCalibrator::pack(m);
                               });
        return fit (sourceLinks, initialParams, tgContext, mfContext, calContext, targetSurface);

    }
    bool FitterTool::abortSingleStation(const Acts::CalibrationContext& calContext,
                                        const ActsTrk::MutableTrackContainer::ConstTrackProxy trajectory) const {
        const EventContext& ctx{*calContext.get<const EventContext*>()};
        unsigned nStations = m_summaryTool->countMuonStations(ctx, trajectory);
        if (nStations > 1) {
            ATH_MSG_VERBOSE(__func__<<"() "<<__LINE__<<" - Fit has enough stations "<<nStations<<" \n"<<print(calContext, trajectory));
            return false;
        }
        ATH_MSG_DEBUG(__func__<<"() "<<__LINE__<<" - Abort fit \n"<<print(calContext, trajectory)); 
        return true;
    }
    std::unique_ptr<ActsTrk::MutableTrackContainer> 
        FitterTool::fit(const std::vector<Acts::SourceLink>& sourceLinks,
                        const Acts::BoundTrackParameters& initialParams,
                        const Acts::GeometryContext& tgContext,
                        const Acts::MagneticFieldContext& mfContext,
                        const Acts::CalibrationContext& calContext,
                        const Acts::Surface* /*targetSurface*/) const {

        Acts::PropagatorPlainOptions propagationOption{tgContext, mfContext};
        propagationOption.maxSteps = m_doMaxSteps;
        propagationOption.pathLimit = m_maxPathLength;
        propagationOption.maxTargetSkipping = m_maxSurfaces;
        propagationOption.stepping.stepSizeCutOff  = m_minStepSize;

        Gx2FitterOptions_t options{tgContext, mfContext, calContext, 
                                    m_extensions, std::move(propagationOption)}; 
                                    
        detail::OutlierFinder::Config outlierCfg{};
        outlierCfg.logger = m_logger.get();
        outlierCfg.maxPullChi2 = m_measOutlierCut;
        outlierCfg.iterCounter = m_skipOutlieIter;
        detail::OutlierFinder outlierFinder{std::move(outlierCfg)};
        options.extensions.outlierFinder.connect<&detail::OutlierFinder::isOutlier>(&outlierFinder);

        detail::Calibrator::Config calibCfg{};
        calibCfg.logger = m_logger.get();
        calibCfg.calibrator = &m_uncalibMeasCalibrator;
        detail::Calibrator calibrator{std::move(calibCfg)};
        options.extensions.calibrator.connect<&detail::Calibrator::calibrate>(&calibrator);

        options.doMultipleScattering = m_doScattering;
        options.doEnergyLoss = m_doEnergyLoss;
        options.nUpdateMax = m_maxIter;
        options.momentumCutOff = m_momentumCutOff;
        options.maxDirectionFlips = m_maxSurfFlicker;
        options.goodChi2 = m_redChiSqCutOff;
        options.relChi2changeCutOff = m_relChiSqConvergence;
        options.elossCutOff = m_eLossCutOff;
        options.radiativeSigmaScale = m_radSigmaScale;
        auto tracks = std::make_unique<ActsTrk::MutableTrackContainer>(ActsTrk::MutableTrackBackend{},
                                                                       ActsTrk::MutableTrackStateBackend{});

        bool ok{false};
        std::visit([&](const auto& fitter) {
            using Fitter_t = std::decay_t<decltype(fitter)>;
            if constexpr(std::is_same_v<Fitter_t, std::monostate>) {
                ATH_MSG_WARNING("The fitter is uninitalized. That should not happen");
            } else {
                ok = fitter.fit(sourceLinks.begin(), sourceLinks.end(), 
                                initialParams, options, *tracks).ok();
            }
        }, m_fitter);
        if (!ok) {
            ATH_MSG_DEBUG(__func__<<"() "<<__LINE__<<" - Fit failed\n "
                <<initialParams<<", momentum: "<<initialParams.absoluteMomentum()<<"\n"
                <<print(calContext, sourceLinks));
            return nullptr;
        }
        ActsTrk::TrackContainerUtils::addFitterTypeProperty(*tracks);
        for (auto trkProxy : *tracks) {
            ActsTrk::TrackContainerUtils::setFitterType(trkProxy, xAOD::TrackFitter::GlobalChi2Fitter);
        }
        return tracks;
    }
}