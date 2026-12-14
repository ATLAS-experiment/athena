/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONTRACKFINDINGALGS_MLMSTRACKFINDINGALG_H
#define MUONTRACKFINDINGALGS_MLMSTRACKFINDINGALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "CxxUtils/checker_macros.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"

#include "MuonTrackEvent/MsTrackSeed.h"
#include "xAODMuon/MuonSegmentContainer.h"

#include "ActsEvent/AuxiliaryMeasurementHandler.h"
#include "ActsEvent/ContextUtility.h"
#include "ActsEvent/TrackContainer.h"
#include "ActsGeometryInterfaces/IExtrapolationTool.h"
#include "ActsGeometryInterfaces/ITrackingGeometrySvc.h"
#include "ActsToolInterfaces/IFitterTool.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"

#include "MuonInferenceInterfaces/ITrackGraphRegressorTool.h"
#include "MuonInferenceInterfaces/SegmentEdgeGraphData.h"
#include "MuonInferenceInterfaces/TrackGraphBuilder.h"
#include "MuonRecToolInterfacesR4/ISpacePointCalibrator.h"
#include "MuonRecToolInterfacesR4/ITrackSeedingTool.h"
#include "MuonRecToolInterfacesR4/ITrackSummaryTool.h"

#include <array>
#include <atomic>
#include <fstream>
#include <mutex>
#include <optional>
#include <unordered_set>
#include <vector>

namespace MuonR4 {
    /** @brief Muon-spectrometer track finding with the GNN track regressor: the ML seeds that pass the cuts on
     *         the regressor's prediction (q*pT, eta, phi at the seed's front segment) become the tracks.
     *
     *  Drop-in replacement of MsTrackFindingAlg (same outputs: MuonMsTracks, MsTrackSeeds, the
     *  "parentSeed" and "muonSegLinks" track columns). Per event:
     *   1) the seeding tool (the ML seeder) builds the seeds;
     *   2) every seed is cut out of the edge classifier's segment graph (MuonML::TrackGraph, the
     *      definition the regressor was trained on) and all seeds are regressed in one ONNX call;
     *   3) the seeds are taken in the seeder's order, as in MsTrackFindingAlg; a seed becomes a
     *      track if it passes the quality cuts on the prediction (pT, eta consistency with the
     *      seed, relative sigma(q/p) of models with an uncertainty head) and does not overlap the
     *      tracks already made (overlap markers of the seeder, shared hits, same kinematics). The
     *      seeder's seeds span at least two station layers, so there is no station cut;
     *   4) the track parameters are the seeding tool's start parameters with the regressed q/p (and
     *      optionally direction), expressed at the calorimeter exit as in MsTrackFindingAlg. The
     *      track's states are the seed's measurements (non-outliers) only, without parameters, as
     *      ActsTrk::SeedToTrackCnvAlg makes for seed tracks: the regressed track has no trajectory;
     *      the refit makes one.
     *   5) Refit (on by default): every accepted track is refitted with the track fit of MsTrackFindingAlg,
     *      started from the regressor's parameters; the fitted track replaces the regressed one if the fit
     *      converges, keeps the track's stations and agrees with the regressed q/p (RefitMaxPull). It gives the
     *      track the pT resolution of the fit. The track selection is the same with and without the refit.
     *  Without the refit (Refit=False), no measurement is calibrated and no chi2 is computed (chi2 = 0).
     *
     *  Debug options (all off by default): DEBUG/VERBOSE messages, a per-seed text dump
     *  (DebugSeedDumpFile, with the truth owner of the seed) and a decision summary in finalize
     *  (PrintSummary). */
    class MlMsTrackFindingAlg : public AthReentrantAlgorithm {
        public:
            using AthReentrantAlgorithm::AthReentrantAlgorithm;
            virtual ~MlMsTrackFindingAlg();

            virtual StatusCode initialize() override final;
            virtual StatusCode execute(const EventContext& ctx) const override final;
            virtual StatusCode finalize() override final;

            /** @brief What happened to a seed */
            enum class Decision : std::uint8_t {
                Accepted = 0,    //!< became a track
                Overlap,         //!< overlap marker triggered by an earlier track (MsTrackFindingAlg logic)
                NoPrediction,    //!< no candidate graph, the regressor graph is not available, or a non-finite output
                LowPt,           //!< predicted pT below MinPt, or momentum below 100 MeV
                DeltaEta,        //!< |eta(pred) - eta(innermost segment)| above max(MaxDeltaEta, DeltaEtaPtScale / pT)
                Sigma,           //!< sigma(q/p) / |q/p| above MaxRelSigmaQOverP
                SharedSegments,  //!< more than MaxSharedSegments segments already on a track
                SharedHits,      //!< more than MaxSharedHitFraction of the measurements already on a track
                Duplicate,       //!< same charge and direction as an accepted track (RemoveDuplicates)
                NoStartPars,     //!< no start parameters (seeding tool failed and no fallback)
                FallbackPt,      //!< fallback start parameters and predicted pT below FallbackMinPt
                NoStates,        //!< no measurement could be put on the track
                CaloExit,        //!< failed extrapolation to the calorimeter exit (ignoreFailedExtpMsEntrance=false)
                nDecisions
            };
            static constexpr std::size_t kNDecisions = static_cast<std::size_t>(Decision::nDecisions);
            /** @brief What happened to the refit of an accepted track (Refit) */
            enum class RefitStatus : std::uint8_t {
                NotTried = 0,    //!< refit off, or the seed was not accepted
                Used,            //!< the fitted track replaces the regressed one
                FitFailed,       //!< the fit did not converge: regressed track kept
                LostStations,    //!< the fitted track has fewer stations: regressed track kept
                Pull,            //!< |q/p(fit) - q/p(regressed)| > RefitMaxPull * sigma(q/p): regressed track kept
                nStatus
            };
            static constexpr std::size_t kNRefitStatus = static_cast<std::size_t>(RefitStatus::nStatus);
            /** @brief Per-seed details for the counters and the debug dump */
            struct SeedInfo {
                bool usedFallback{false};
                std::size_t nStations{0};
                RefitStatus refit{RefitStatus::NotTried};
                /// fitted q/p [1/GeV] at the start surface, if a fit converged
                double refitQOverP{0.};
            };
            using Prediction_t = std::optional<MuonML::TrackGraphPrediction>;
            using MeasSet_t = std::unordered_set<const xAOD::UncalibratedMeasurement*>;
            using MeasVec_t = std::vector<const xAOD::UncalibratedMeasurement*>;
            using PseudoMeasHandle_t = ActsTrk::AuxiliaryMeasurementHandler::MeasurementProvider;
            /// One container per accepted track (its track 0), copied to the output at the end of the event
            using TrackList_t = std::vector<std::unique_ptr<ActsTrk::MutableTrackContainer>>;
            /** @brief What the accepted tracks of the event use: for the overlap cuts */
            struct EventCache {
                std::unordered_set<const xAOD::MuonSegment*> segments{};
                MeasSet_t measurements{};
                /// predicted charge, eta and phi of every accepted track
                std::vector<std::array<float, 3>> kinematics{};
            };

        private:
            /** @brief Builds one candidate graph per seed and regresses all of them in one call.
             *  @param preds: one entry per seed, std::nullopt if the seed has no graph */
            StatusCode regressSeeds(const EventContext& ctx, const MsTrackSeedContainer& seeds,
                                    std::vector<Prediction_t>& preds) const;

            /** @brief Applies the quality cuts and, if passed, appends the track of the seed to accepted
             *         and what it uses to the event cache
             *  @param auxMeasContainer: auxiliary measurements of the refit (Refit), nullptr otherwise */
            Decision makeTrack(const EventContext& ctx, const Acts::GeometryContext& tgContext,
                               const Acts::MagneticFieldContext& mfContext, const Acts::CalibrationContext& calContext,
                               const MsTrackSeed& seed, const MuonML::TrackGraphPrediction& pred,
                               EventCache& cache, TrackList_t& accepted,
                               PseudoMeasHandle_t* auxMeasContainer, SeedInfo& info) const;

            /** @brief Refit of an accepted track (Refit): the fit of MsTrackFindingAlg on the seed's measurements,
             *         started from the track's start parameters. Returns the fit result if it replaces the
             *         regressed track, nullptr otherwise; info.refit says why. */
            std::unique_ptr<ActsTrk::MutableTrackContainer> refitTrack(const EventContext& ctx,
                                                                       const Acts::GeometryContext& tgContext,
                                                                       const Acts::MagneticFieldContext& mfContext,
                                                                       const Acts::CalibrationContext& calContext,
                                                                       const MsTrackSeed& seed,
                                                                       const Acts::BoundTrackParameters& startPars,
                                                                       double sigmaQOverP,
                                                                       PseudoMeasHandle_t& auxMeasContainer,
                                                                       SeedInfo& info) const;

            /** @brief The fit's measurements, as MsTrackFindingAlg::collectMeasurements: the seed's non-outlier
             *         measurements with the drift signs of their segments, plus two auxiliary phi measurements
             *         if the seed has fewer than two */
            MeasVec_t fitMeasurements(const Acts::GeometryContext& tgContext, const Acts::BoundTrackParameters& startPars,
                                      const MsTrackSeed& seed, PseudoMeasHandle_t& auxMeasContainer) const;

            /** @brief The seed's measurements put on the track: no outliers, no auxiliary ones */
            MeasVec_t collectMeasurements(const MsTrackSeed& seed) const;

            /** @brief Start parameters: the seeding tool's estimate with the regressed q/p (and direction
             *         if UseRegressedDirection), or curvilinear parameters at the innermost segment with
             *         the regressed direction if the estimate fails and AllowFallbackStart is set. */
            std::optional<Acts::BoundTrackParameters> startParameters(const EventContext& ctx,
                                                                      const Acts::GeometryContext& tgContext,
                                                                      const MsTrackSeed& seed,
                                                                      const MuonML::TrackGraphPrediction& pred,
                                                                      double qOverP, double sigmaQOverP,
                                                                      bool& usedFallback) const;

            /** @brief Appends one measurement-only state (surface, source link, measurement flag; no parameters)
             *         per measurement, in the order of their surfaces along the start direction.
             *  @param measurements: sorted in place
             *  @return the number of measurement dimensions */
            std::size_t fillTrackStates(const Acts::GeometryContext& tgContext,
                                        const Acts::BoundTrackParameters& startPars,
                                        MeasVec_t& measurements,
                                        ActsTrk::MutableTrackContainer::TrackProxy track) const;

            /** @brief Extrapolates the track parameters back to the calorimeter exit (MsTrackFindingAlg) */
            bool expressAtCaloExit(const EventContext& ctx,
                                   ActsTrk::MutableTrackContainer::TrackProxy track) const;

            /** @brief Per-seed line of the debug dump */
            void dumpSeed(const EventContext& ctx, std::size_t seedIdx, const MsTrackSeed& seed,
                          const Prediction_t& pred, Decision decision, const SeedInfo& info) const;

            /// Tools and services
            ToolHandle<ITrackSeedingTool> m_seedingTool{this, "SeedingTool", ""};
            ToolHandle<MuonML::ITrackGraphRegressorTool> m_regressor{this, "RegressorTool", "",
                "GNN track regressor (trackgraph_batched_v1); its sigma(q/p) is used if SigmaOutputName is set"};
            ToolHandle<ActsTrk::IExtrapolationTool> m_extrapolationTool{this, "ExtrapolationTool", ""};
            ServiceHandle<ActsTrk::ITrackingGeometrySvc> m_trackingGeometrySvc{this, "TrackingGeometrySvc", "ActsTrackingGeometrySvc"};
            ToolHandle<MuonR4::ITrackSummaryTool> m_summaryTool{this, "SummaryTool", ""};
            /// Refit: the track fit and the calibration tool of MsTrackFindingAlg
            ToolHandle<ActsTrk::IFitterTool> m_trackFitTool{this, "FittingTool", ""};
            ToolHandle<ISpacePointCalibrator> m_calibTool{this, "Calibrator", ""};
            ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "IdHelperSvc", "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};
            ActsTrk::ContextUtility m_ctxProvider{this};
            /// Refit: the auxiliary phi measurements that the fit adds to seeds with fewer than two phi
            /// measurements, as in MsTrackFindingAlg (not recorded with Refit=False)
            ActsTrk::AuxiliaryMeasurementHandler m_auxMeasHandler{this};

            /// Data
            SG::ReadHandleKey<MuonML::SegmentEdgeGraphData> m_graphKey{this, "SegmentGraphKey", "MlSegmentEdgeGraph",
                "Segment graph of the edge classifier (SegmentEdgeInferenceAlg GraphOutputKey)"};
            SG::WriteHandleKey<MsTrackSeedContainer> m_msTrkSeedKey{this, "MsTrkSeedKey", "MsTrackSeeds"};
            SG::WriteHandleKey<ActsTrk::TrackContainer> m_writeKey{this, "TrackWriteKey", "MuonMsTracks"};

            /// Candidate graph
            Gaudi::Property<std::string> m_regGraph{this, "RegressorGraph", "seed/classifier/0/0",
                "Candidate graph of every seed, MuonML::TrackGraph::toString format; must be the regressor's training definition"};

            /// Quality cuts
            Gaudi::Property<double> m_minPt{this, "MinPt", 0., "Minimum predicted pT [GeV] (0: no cut)"};
            Gaudi::Property<double> m_maxDEta{this, "MaxDeltaEta", 0.,
                "Maximum |eta(pred) - eta(innermost segment position)| (0: no cut)"};
            Gaudi::Property<double> m_dEtaPtScale{this, "DeltaEtaPtScale", 0.,
                "If > 0, the MaxDeltaEta window opens to DeltaEtaPtScale / pT(pred) [GeV] at low pT "
                "(multiple scattering and bending)"};
            Gaudi::Property<double> m_maxRelSigma{this, "MaxRelSigmaQOverP", 0.,
                "Maximum sigma(q/p) / |q/p| of the regressor (models with an uncertainty head; 0: no cut)"};
            Gaudi::Property<int> m_maxShared{this, "MaxSharedSegments", -1,
                "Maximum number of the seed's segments already on an accepted track (-1: no cut)"};
            Gaudi::Property<double> m_maxSharedHitFrac{this, "MaxSharedHitFraction", -1.,
                "Maximum fraction of the seed's measurements already on an accepted track (< 0: no cut). "
                "Removes the duplicates made of other segments of the same hits"};
            Gaudi::Property<bool> m_removeDuplicates{this, "RemoveDuplicates", false,
                "Reject a seed with the same predicted charge and direction (DuplicateMaxDeltaEta/Phi) as an accepted "
                "track: the same muon seen again, e.g. in the overlapping large and small sectors"};
            Gaudi::Property<double> m_dupMaxDEta{this, "DuplicateMaxDeltaEta", 0.1};
            Gaudi::Property<double> m_dupMaxDPhi{this, "DuplicateMaxDeltaPhi", 0.25};
            Gaudi::Property<double> m_fallbackMinPt{this, "FallbackMinPt", 0.,
                "Minimum predicted pT [GeV] of seeds without start parameters from the seeding tool (0: no cut)"};

            /// Track parameters
            Gaudi::Property<double> m_momentumOffset{this, "MomentumOffset", 0.,
                "Added to the predicted momentum [GeV] (e.g. energy loss between the regressor's target and the start surface)"};
            Gaudi::Property<double> m_momentumRes{this, "MomentumResolution", 0.15,
                "Relative q/p uncertainty of the track covariance if the regressor gives no sigma"};
            Gaudi::Property<bool> m_useRegressedDirection{this, "UseRegressedDirection", false,
                "Track direction from the regressor's eta/phi instead of the seeding tool's estimate"};
            Gaudi::Property<bool> m_allowFallbackStart{this, "AllowFallbackStart", true,
                "If the seeding tool gives no start parameters: curvilinear parameters at the innermost segment "
                "with the regressed direction"};
            /// Covariance of the fallback start parameters (the q/p element is the regressor's sigma(q/p)). The
            /// direction uncertainties are between the regressor's measured resolutions (width68 against the truth
            /// muon at its production vertex, Z->mumu at mu=200, pure seeds): theta 8 / 3 mrad and phi 36 / 15 mrad
            /// for truth pT 10-20 / above 20 GeV; the fallback seeds have a predicted pT above FallbackMinPt = 10 GeV
            Gaudi::Property<double> m_fallbackSigmaPos{this, "FallbackSigmaPosition", 10.,
                "Fallback start parameters: uncertainty [mm] of the two local positions (innermost segment position)"};
            Gaudi::Property<double> m_fallbackSigmaTheta{this, "FallbackSigmaTheta", 0.005,
                "Fallback start parameters: uncertainty of the regressed theta [rad]"};
            Gaudi::Property<double> m_fallbackSigmaPhi{this, "FallbackSigmaPhi", 0.03,
                "Fallback start parameters: uncertainty of the regressed phi [rad]"};
            Gaudi::Property<bool> m_expressAtMsEntrance{this, "expressAtMsEntrance", true};
            /// Refit
            Gaudi::Property<bool> m_refit{this, "Refit", true,
                "Refit every accepted track with FittingTool from the regressor's parameters; the fitted track is "
                "kept if the fit converges, keeps the track's stations and passes RefitMaxPull, else the regressed one. "
                "False: the regressed parameters, no track fit"};
            Gaudi::Property<double> m_refitMaxPull{this, "RefitMaxPull", 0.,
                "If > 0, the refit is used only if |q/p(fit) - q/p(regressed)| < RefitMaxPull * sigma(q/p) of the "
                "regressor (0: no check)"};
            Gaudi::Property<bool> m_ignoreFailedMsEntrance{this, "ignoreFailedExtpMsEntrance", true};

            /// Debug (off by default)
            Gaudi::Property<std::string> m_seedDumpFile{this, "DebugSeedDumpFile", "",
                "Development: per-seed text dump (prediction, cuts, decision, truth owner of the seed); empty = off"};
            Gaudi::Property<bool> m_printSummary{this, "PrintSummary", false,
                "Development: decision counters in finalize"};

            MuonML::TrackGraph::Options m_regOptions{};

            /// Decision counters (PrintSummary)
            mutable std::array<std::atomic<std::uint64_t>, kNDecisions> m_decisions ATLAS_THREAD_SAFE{};
            mutable std::atomic<std::uint64_t> m_nEvents ATLAS_THREAD_SAFE{0};
            mutable std::atomic<std::uint64_t> m_nFallback ATLAS_THREAD_SAFE{0};
            mutable std::atomic<std::uint64_t> m_nCaloExitFailed ATLAS_THREAD_SAFE{0};
            mutable std::atomic<std::uint64_t> m_nWithoutGraph ATLAS_THREAD_SAFE{0};
            mutable std::array<std::atomic<std::uint64_t>, kNRefitStatus> m_refitCounts ATLAS_THREAD_SAFE{};

            /// Debug dump
            mutable std::mutex m_dumpMutex ATLAS_THREAD_SAFE{};
            mutable std::ofstream m_dump ATLAS_THREAD_SAFE{};
    };
}

#endif
