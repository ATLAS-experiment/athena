/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONTRACKFINDINGTOOLS_FITTERUTILS_H
#define MUONTRACKFINDINGTOOLS_FITTERUTILS_H


#include "GeoPrimitives/GeoPrimitives.h"
#include "GeoPrimitives/GeoPrimitivesToStringConverter.h"

#include "ActsEvent/TrackContainer.h"
#include "ActsCalibrators/xAODUncalibMeasCalibrator.h"
#include "ActsInterop/Logger.h"

#include "xAODMuonPrepData/MdtDriftCircle.h"
#include "xAODMuonPrepData/UtilFunctions.h"
#include "ActsGeoUtils/SurfacePlacement.h"
#include "ActsGeoUtils/VolumePlacement.h"


namespace MuonR4::detail {
    using ConstTrackStateProxy = ActsTrk::MutableTrackContainer::ConstTrackStateProxy;
    using TrackStateProxy = ActsTrk::MutableTrackContainer::TrackStateProxy;
   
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
                double maxStartPullChi2{50.};
                /** @brief The maximum allowed chi2 over all iterations*/
                double maxPullChi2{5.};
                /** @brief Number of first iterations in which the outlier finder is 
                 *         not yet active */
                unsigned iterCounter{2u};
            };
            explicit OutlierFinder(Config&& cfg): m_cfg{std::move(cfg)} {}

            bool isOutlier(ConstTrackStateProxy trackState) const {
                unsigned& counter = m_measCounter[trackState.referenceSurface().geometryId()];
                if (counter++ < m_cfg.iterCounter){
                    return false;
                }
                ACTS_VERBOSE(__func__<<"() "<<__LINE__<<" - track state"<<trackState.referenceSurface().geometryId()
                                  <<", chi2: "<<trackState.chi2());
                return trackState.chi2() >= std::max(m_cfg.maxPullChi2, m_cfg.maxStartPullChi2 / 
                                            std::max(counter - m_cfg.iterCounter, 1u));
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
        
        /** @brief Helper struct to handle the Alignment Effects On Track. A temporary 
         *         geometry context is created which acts like a shallow copy of the upstream
         *         context. In each iteration of the fit, the AlignEffectOnTrackContext writes
         *         the surface transforms with updated AEOT corrections into the shallow copy
         *         context. The temporary context is then used to reevaluated the local track
         *         parameters and to calculate the Jacobians */
        struct AlignEffectsOnTrackContext {
            /** @brief Constructor with the upstream GeometryContext
             *  @param tgContext: The pre-aligned geometry context */
            explicit AlignEffectsOnTrackContext(const ActsTrk::GeometryContext& tgContext):
                alignmentContext{ActsTrk::GeometryContext::makeShallowCopy(tgContext)} {
            }
            /** @brief Apply alignment corrections to the surface and store the result in
             *         the alignment context. The surface is required to be alignable in 
             *         order to perform the update. As the AlignmentContext passed holds 
             *         a const pointer to the AlignmentContext held by this class, it's 
             *         just checked that this relation is actually established.
             *         The method satisfies the AlignmentUpdator delegate signature 
             *  @param tgContext: The pre-aligned geometry context
             *  @param surface: The surface to be corrected by the alignment transform
             *  @param alignTrf: The alignment correction to apply to the surface position
             *  @param alignContext: The mutable reference to the target alignment context */
            Acts::Result<void> updateAlignment(const Acts::GeometryContext& tgContext,
                                               const Acts::Surface& surface,
                                               const Acts::Transform3& alignTrf,
                                               Acts::GeometryContext& alignContext,
                                               const Acts::Logger& logger) const {
                if (!alignContext.hasValue() || 
                    alignContext.get<const ActsTrk::GeometryContext*>() != std::addressof(alignmentContext)) {
                    ACTS_WARNING(__func__<<"() "<<__LINE__<<" - Invalid alignment context is given");
                    return Acts::Result<void>::failure(MuonExperimental::GlobalChiSquareFitterError::InvalidConfiguration);
                }
                if (!surface.isAlignable()) {
                    ACTS_WARNING(__func__<<"() "<<__LINE__<<" - The surface "<<surface.toString(tgContext)
                                <<" must be alignable");
                    return Acts::Result<void>::failure(std::make_error_code(std::errc::invalid_argument));
                }
                const auto* placement  = dynamic_cast<const ActsTrk::SurfacePlacement*>(surface.surfacePlacement());
                if (!placement) {
                    ACTS_WARNING(__func__<<"() "<<__LINE__<<" - The placement of surface "<<
                                surface.toString(tgContext)<<" is unknown");
                    return Acts::Result<void>::failure(std::make_error_code(std::errc::invalid_argument));           
                }
                ActsTrk::detail::TransformStore& detStore{*alignmentContext.getStore(placement->detectorType())->trackingAlignment};
                Acts::Transform3 trf{placement->localToGlobalTransform(tgContext)* alignTrf};
                detStore.setTransform(placement->ticket(), std::move(trf));

                ACTS_VERBOSE(__func__<<"() "<<__LINE__<<" - Test injection\n align trf:"<<Amg::toString(alignTrf)
                                   <<"\n injected: "<<Amg::toString(surface.localToGlobalTransform(tgContext).inverse()*
                                                         surface.localToGlobalTransform(alignContext)));

                return Acts::Result<void>::success();
            }
            /** @brief The shallow copy alignment context. The context is mutable such 
             *         that it can be modified by the updator method, that has to be
             *         a const method in order to satisfy the delegate. The mutablility
             *         is safe as context is only exists during the track fit. */
            mutable ActsTrk::GeometryContext alignmentContext ATLAS_THREAD_SAFE{}; 
        };

}

#endif