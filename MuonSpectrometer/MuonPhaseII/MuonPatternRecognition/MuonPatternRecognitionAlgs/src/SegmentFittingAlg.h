/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONR4_MUONPATTERNRECOGNTIONALGS_SEGMENTFITTINGALG__H
#define MUONR4_MUONPATTERNRECOGNTIONALGS_SEGMENTFITTINGALG__H


#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "StoreGate/WriteHandleKey.h"
#include "StoreGate/ReadDecorHandleKeyArray.h"


#include "MuonSpacePoint/CalibratedSpacePoint.h"
#include "MuonRecToolInterfacesR4/ISpacePointCalibrator.h"
#include "MuonRecToolInterfacesR4/IPatternVisualizationTool.h"

#include "MuonPatternEvent/MuonPatternContainer.h"
#include "MuonPatternEvent/SegmentFitterEventData.h"
#include "MuonPatternEvent/MuonHoughDefs.h"

#include "MuonPatternHelpers/SegmentAmbiSolver.h"
#include "MuonPatternHelpers/SegmentLineFitter.h"
#include "MuonPatternHelpers/MdtSegmentSeedGenerator.h"


namespace MuonR4 {
    /**  @brief The SegmentFittingAlg fits straight lines to the 
     *          Mdt/Rpc/Tgc hits associated with the SegmentSeedPatterns.
     *          The pattern parameters in the bending direction are refined 
     *          by constructing the tangent to two Mdt measurements and then
     *          by associating other measurements to the seed. If the procedure
     *          succeeds, the hits are passed through the straight line procedure.
     *          At the end of the fit, ambiguities amongst the segment candidates 
     *          are removed based on the degrees of freedom and the chi2 fit quality */
    class SegmentFittingAlg: public AthReentrantAlgorithm {
        public:
            using AthReentrantAlgorithm::AthReentrantAlgorithm;
            virtual ~SegmentFittingAlg();
            virtual StatusCode initialize() override;
            virtual StatusCode execute(const EventContext& ctx) const override;
        private:
            using SegmentVec_t = std::vector<std::unique_ptr<Segment>>;

            using Parameters = SegmentFit::Parameters;
            /** @brief Fit the hits from the pattern seed to segment candidates. Tangent lines
             *         to a pair of drift circles are constructed. The remaining hits are associated
             *         based on their chi2 compability. Good seeds are then fitted to segments including
             *         an outlier rejection and hole recovery procedure
             * @param ctx: Event context to access the conditions data needed for calibration
             * @param gctx: Geometry context to access the transforms of the particular reference
             *              surfaces.
             * @param seed: The segment seed from which the parameters in non-bending direction &
             *              the associated hits are taken */
            SegmentVec_t fitSegmentSeed(const EventContext& ctx,
                                        const ActsTrk::GeometryContext& gctx,
                                        const SegmentSeed* seed) const;             
            /** @brief Resolve the ambiguity amongst the segment candidates within a spectrometer
                       sector. Segments are rejected if they share hits with other segments and if 
                       they have poorer quality.
              @param gctx: GeometryContext to compare the local parameters
              @param segmentCandidates: The list of segments to be resolved */
            void resolveAmbiguities(const ActsTrk::GeometryContext& gctx,
                                    SegmentVec_t& segmentCandidates) const;


            /** @brief For BIL (specifically around eta3 chambers), there are cases where only a single multilayer is crossed by the muon trajectory (because of the instrumentation gap)
             This function returns a set of recovery hits that are only from a multilayer which is crossed by the pattern seed. */
            std::optional<SpacePointPerLayerSplitter::HitVec> makeBilRecoveryHits(const SegmentSeed& seed) const;
            /** @brief BIM/BIR chambers are treated as the same sector, however, they don't overlap in many instances. Therefore, Mdt segment seeding might fail in these cases.
             This function returns a set of recovery hits that are only either from BIM or BIR multilayers (and the neighbouring ones) compatible with the pattern seed. */
            std::optional<SpacePointPerLayerSplitter::HitVec> makeBimBirRecoveryHits( const SegmentSeed& seed) const;

            /// ReadHandle of the seeds
            SG::ReadHandleKey<SegmentSeedContainer> m_seedKey{this, "ReadKey", "MuonHoughStationSegmentSeeds"};
            // write handle key for the output segment seeds 
            SG::WriteHandleKey<SegmentContainer> m_outSegments{this, "OutSegmentContainer", "R4MuonSegments"};
            // access to the ACTS geometry context 
            ActsTrk::GeoContextReadKey_t m_geoCtxKey{this, "AlignmentKey", "ActsAlignment", "cond handle key"};
            /// IdHelperSvc
            ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc", "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
            /// Handle to the space point calibrator
            ToolHandle<ISpacePointCalibrator> m_calibTool{this, "Calibrator", "" };
            /// Pattern visualization tool
            ToolHandle<MuonValR4::IPatternVisualizationTool> m_visionTool{this, "VisualizationTool", ""};

            Gaudi::Property<bool> m_doT0Fit{this, "fitSegmentT0", true};
            /// @brief With the t0 fit: refit a seed without t0 if its fit with t0 does not converge or ends with a non-positive variance
            Gaudi::Property<bool> m_refitWithoutT0{this, "refitWithoutT0", true};
            /// @brief With the t0 fit: fit seeds without t0 if no MDT multilayer has drift circles on both sides of the wires
            Gaudi::Property<bool> m_rejectWeakTopologies{this, "rejectWeakTopologies", true};
            Gaudi::Property<bool> m_recalibInFit{this, "recalibInFit" , false};
            /// @brief Try first to fit the pattern parameters. Then proceed with the straw line tangents
            Gaudi::Property<bool> m_tryPatternPars{this, "tryPatternPars", false};
            /// @brief Use the expliciit Hessian in the residual calculation
            Gaudi::Property<bool> m_hessianResidual{this, "useHessianResidual", false};
            /// Add beamline constraint
            Gaudi::Property<bool> m_doBeamspotConstraint{this, "doBeamspotConstraint", false};
            /** @brief Radial covariance on th beam spot measurment */
            Gaudi::Property<double> m_beamSpotR{this, "BeamSpotRadius", 30.* Gaudi::Units::cm};
            /** @brief Longitudinal covariance on the beam spo measurement */
            Gaudi::Property<double> m_beamSpotL{this, "BeamSpotLength", 2. * Gaudi::Units::m};
            static constexpr auto s_stIdxMax = Acts::toUnderlying(Muon::MuonStationIndex::StIndex::StIndexMax);
            /** @brief Maximum allowed distance of the segment seed line to the beam spot measurement
             *         expressed in relative units of the beamspot radius. The threshold may
             *         be relaxed for particular station indices. */
            Gaudi::Property<std::vector<double>> m_seedMaxBsR{this, "SeedMaxDistanceBsRadius", 
                                                              std::vector<double>(s_stIdxMax, 2.)};
            Gaudi::Property<std::vector<double>> m_seedMaxBsL{this, "SeedMaxDistanceBsLength", 
                                                              std::vector<double>(s_stIdxMax, 2.)};

            /** @brief Two mdt seeds are the same if their defining parameters match wihin */
            Gaudi::Property<double> m_seedHitChi2{this, "ResoSeedHitAssoc", 5. };
            /** @brief Toggle seed recalibration. The two seed circles are recalibrated using 
             *         the initial seed */
            Gaudi::Property<bool> m_recalibSeed{this, "SeedRecalibrate", false};
            /** Cut on the segment chi2 / nDoF to launch the outlier removal */
            Gaudi::Property<double> m_outlierRemovalCut{this, "OutlierRemoval", 5.};
            Gaudi::Property<double> m_recoveryPull{this, "RecoveryPull", 5.};
            /** @brief Minimum number of precision hits to accept the segment */
            Gaudi::Property<unsigned> m_precHitCut{this, "PrecHitCut" , 3};
            /** @brief Use the fast Mdt fitter where possible */
            Gaudi::Property<bool> m_useFastFitter{this, "useFastFitter", true};
            /** @brief The fast fitter is treated as a pre fitter */
            Gaudi::Property<bool> m_fastPreFitter{this, "useFastPreFitter", false};
            /** @brief Switch to try the full fit when the fast pre-fitter fails */
            Gaudi::Property<bool> m_ignoreFailedPreFit{this, "ignoreFailedPreFit", false};
            /** @brief Tune the number of iterations */
            Gaudi::Property<unsigned> m_maxIter{this, "maxIterations", 50};
            /** @brief Cut on the number of hits per layer to use the layer for seeding */
            Gaudi::Property<unsigned> m_busyLayerLimit{this, "busyLayerLimit",  4};
            /** @brief Pointer to the ambiguity reosolution */
            std::unique_ptr<SegmentFit::SegmentAmbiSolver> m_ambiSolver{};
            /** @brief Pointer to the actual segment fitter */
            std::unique_ptr<SegmentFit::SegmentLineFitter> m_fitter{};
            /** @brief Pointer to the L-R segment seeder */
            std::unique_ptr<SegmentFit::MdtSegmentSeedGenerator> m_seeder{};

            /** @brief Allow single multilayer fallback when standard segment reconstruction fails */
            Gaudi::Property<bool> m_allowSegmentSeedingFallback{this, "allowSegmentSeedingFallback", true};

            /** @brief Tolerance for the single multilayer edge crossing test, if the trajectory only slighty nicks the second ML still consider as one ML case */
            Gaudi::Property<double> m_singleMlEdgeTolerance{ this, "SingleMlEdgeTolerance", 50. * Gaudi::Units::mm, "For Single-ML fallback to not trigger, the trajectory has to penetrate at least this much into the second multilayer (from either side) in local precision coordinate"};

            /** @brief Tolerance for the single multilayer edge crossing test in the phi projection in case the trajectory only slightly nicks one of the ML */
            Gaudi::Property<double> m_singleMlPhiEdgeTolerance{ this, "SingleMlPhiEdgeTolerance", 0. * Gaudi::Units::mm, "For Single-ML fallback to not trigger, the trajectory has to penetrate at least this much into the second multilayer (from either side) in local phi coordinate"};

            /** @brief Cached BIL station index for quick access */
            int m_bilStation{-1};
            /** @brief Cached BIM station index for quick access */
            int m_bimStation{-1};
            /** @brief Cached BIR station index for quick access */
            int m_birStation{-1};

    };
}


#endif
