/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "MlMsTrackFindingAlg.h"

#include "Acts/Definitions/Units.hpp"
#include "Acts/Surfaces/BoundaryTolerance.hpp"
#include "Acts/Surfaces/PlaneSurface.hpp"
#include "Acts/Surfaces/RectangleBounds.hpp"
#include "Acts/Utilities/AngleHelpers.hpp"

#include "ActsCalibrators/xAODUncalibMeasCalibrator.h"
#include "ActsInterop/UnitConverters.h"
#include "CxxUtils/phihelper.h"
#include "GaudiKernel/PhysicalConstants.h"
#include "MuonTrackEvent/HitSummary.h"
#include "MuonTrackEvent/TrackingHelpers.h"
#include "MuonTruthHelpers/MuonSimHitHelpers.h"
#include "StoreGate/ReadHandle.h"
#include "StoreGate/WriteHandle.h"
#include "TruthUtils/HepMCHelpers.h"
#include "xAODMuonPrepData/UtilFunctions.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <ranges>
#include <span>
#include <sstream>
#include <unordered_map>

using namespace Acts::UnitLiterals;

namespace MuonR4 {

namespace {
    constexpr std::array<const char*, MlMsTrackFindingAlg::kNDecisions> kDecisionNames{
        "accepted", "overlap marker", "no prediction", "predicted pT < MinPt",
        "|deta(pred, seed)| > eta window", "sigma(q/p)/|q/p| > MaxRelSigmaQOverP",
        "shared segments > MaxSharedSegments", "shared hits > MaxSharedHitFraction",
        "duplicate of an accepted track (RemoveDuplicates)", "no start parameters",
        "fallback start and pT < FallbackMinPt", "no measurement states", "calo-exit extrapolation failed"};
    constexpr std::array<const char*, MlMsTrackFindingAlg::kNRefitStatus> kRefitNames{
        "not tried", "fitted track used", "fit failed (regressed kept)", "fit lost stations (regressed kept)",
        "fit q/p pull > RefitMaxPull (regressed kept)"};

    constexpr std::size_t toIdx(MlMsTrackFindingAlg::Decision d) { return static_cast<std::size_t>(d); }
    constexpr std::size_t toIdx(MlMsTrackFindingAlg::RefitStatus r) { return static_cast<std::size_t>(r); }

    const xAOD::MuonSegment* innermostSegment(std::span<const xAOD::MuonSegment* const> segments) {
        return *std::ranges::min_element(segments, {}, [](const xAOD::MuonSegment* seg) {
            return seg->position().mag();
        });
    }
}

MlMsTrackFindingAlg::~MlMsTrackFindingAlg() = default;

StatusCode MlMsTrackFindingAlg::initialize() {
    ATH_CHECK(m_seedingTool.retrieve());
    ATH_CHECK(m_regressor.retrieve());
    ATH_CHECK(m_summaryTool.retrieve());
    ATH_CHECK(m_extrapolationTool.retrieve(EnableTool{m_expressAtMsEntrance}));
    ATH_CHECK(m_trackingGeometrySvc.retrieve());
    ATH_CHECK(m_ctxProvider.initialize());
    ATH_CHECK(m_graphKey.initialize());
    ATH_CHECK(m_msTrkSeedKey.initialize(SG::AllowEmpty));
    ATH_CHECK(m_writeKey.initialize());
    // the auxiliary phi measurements are only made by the fit of the refit
    ATH_CHECK(m_auxMeasHandler.initialize(m_writeKey.key(), m_refit));
    if (m_refit && (m_trackFitTool.empty() || m_calibTool.empty())) {
        ATH_MSG_ERROR("Refit needs the FittingTool and the Calibrator (MlMsTrackFinderAlgCfg sets them if Refit=True)");
        return StatusCode::FAILURE;
    }
    ATH_CHECK(m_trackFitTool.retrieve(EnableTool{m_refit}));
    ATH_CHECK(m_calibTool.retrieve(EnableTool{m_refit}));
    if (m_refit) {
        ATH_CHECK(m_idHelperSvc.retrieve());
    }

    const auto opts = MuonML::TrackGraph::parseOptions(m_regGraph.value());
    if (!opts) {
        ATH_MSG_ERROR("RegressorGraph '" << m_regGraph.value() << "' is malformed (seed|component/classifier|all/<minScore>/<0|1>)");
        return StatusCode::FAILURE;
    }
    if (opts->nodes != MuonML::TrackGraph::NodeSet::Seed) {
        ATH_MSG_ERROR("RegressorGraph '" << m_regGraph.value() << "': only the 'seed' node set is supported");
        return StatusCode::FAILURE;
    }
    m_regOptions = *opts;
    if (!m_seedDumpFile.value().empty()) {
        m_dump.open(m_seedDumpFile.value());
        if (!m_dump.good()) {
            ATH_MSG_ERROR("Cannot open the debug seed dump " << m_seedDumpFile.value());
            return StatusCode::FAILURE;
        }
        m_dump << "event seed nSeg nSt loc hasPred ptq eta phi sigQoP innerEta innerPhi dEta decision fallback nStTrk "
                  "nOwnerSeg ownerId ownerPt ownerEta ownerPhi ownerQ segIdx segCh refit refitQoP\n";
        ATH_MSG_INFO("Debug: per-seed dump to " << m_seedDumpFile.value());
    }
    ATH_MSG_INFO("Track parameters from the regressor ("
                 << (m_refit ? "refitted with the track fit if it agrees" : "no track fit")
                 << "). Graph '" << MuonML::TrackGraph::toString(m_regOptions)
                 << "', MinPt " << m_minPt.value() << " GeV, MaxDeltaEta " << m_maxDEta.value()
                 << " (DeltaEtaPtScale " << m_dEtaPtScale.value() << " GeV)"
                 << ", MaxRelSigmaQOverP " << m_maxRelSigma.value() << ", MaxSharedSegments " << m_maxShared.value()
                 << ", MaxSharedHitFraction " << m_maxSharedHitFrac.value()
                 << ", RemoveDuplicates " << m_removeDuplicates.value() << " (|deta| < " << m_dupMaxDEta.value()
                 << ", |dphi| < " << m_dupMaxDPhi.value() << "), FallbackMinPt " << m_fallbackMinPt.value()
                 << " GeV, MomentumOffset " << m_momentumOffset.value()
                 << " GeV, UseRegressedDirection " << m_useRegressedDirection.value()
                 << ", AllowFallbackStart " << m_allowFallbackStart.value() << ", Refit " << m_refit.value()
                 << " (RefitMaxPull " << m_refitMaxPull.value() << ")");
    return StatusCode::SUCCESS;
}

StatusCode MlMsTrackFindingAlg::finalize() {
    if (m_dump.is_open()) {
        m_dump.close();
    }
    if (m_printSummary) {
        std::uint64_t nSeeds{0};
        for (const auto& n : m_decisions) nSeeds += n.load();
        std::ostringstream sstr;
        sstr << "Decision summary: " << m_nEvents.load() << " events, " << nSeeds << " seeds";
        for (std::size_t d = 0; d < kNDecisions; ++d) {
            sstr << "\n   " << std::format("{:<40s} {:>9d}  ({:5.1f}%)", kDecisionNames[d], m_decisions[d].load(),
                                           nSeeds ? 100. * m_decisions[d].load() / nSeeds : 0.);
        }
        sstr << "\n   accepted with fallback start parameters: " << m_nFallback.load()
             << "\n   calo-exit extrapolation failures (kept: ignoreFailedExtpMsEntrance): " << m_nCaloExitFailed.load()
             << "\n   events without a usable segment graph: " << m_nWithoutGraph.load();
        if (m_refit) {
            sstr << "\n   refit of the accepted tracks:";
            for (std::size_t r = 1; r < kNRefitStatus; ++r) {
                sstr << "\n     " << std::format("{:<44s} {:>9d}", kRefitNames[r], m_refitCounts[r].load());
            }
        }
        ATH_MSG_INFO(sstr.str());
    }
    return StatusCode::SUCCESS;
}

StatusCode MlMsTrackFindingAlg::execute(const EventContext& ctx) const {
    ATH_MSG_VERBOSE("Run regressor track finding in event " << ctx.eventID().event_number());
    auto seedContainer = std::make_unique<MsTrackSeedContainer>();
    ATH_CHECK(m_seedingTool->findTrackSeeds(ctx, *seedContainer));

    std::vector<Prediction_t> preds;
    ATH_CHECK(regressSeeds(ctx, *seedContainer, preds));

    const Acts::GeometryContext tgContext{m_ctxProvider.getGeometryContext(ctx)};
    const Acts::MagneticFieldContext mfContext{m_ctxProvider.getMagneticFieldContext(ctx)};
    const Acts::CalibrationContext calContext{m_ctxProvider.getCalibrationContext(ctx)};
    ActsTrk::MutableTrackContainer cacheTrkContainer{Acts::VectorTrackContainer{}, Acts::VectorMultiTrajectory{}};
    // the auxiliary phi measurements of the refit's fit, as in MsTrackFindingAlg: only with Refit
    std::optional<ActsTrk::AuxiliaryMeasurementHandler::HandleReturn_t> auxMeasHandle{};
    if (m_refit) {
        auxMeasHandle.emplace(m_auxMeasHandler.makeHandle(ctx, tgContext));
        ATH_CHECK(auxMeasHandle->ok());
    }
    PseudoMeasHandle_t* auxMeasContainer = auxMeasHandle ? &auxMeasHandle->value() : nullptr;
    cacheTrkContainer.addColumn<std::size_t>("parentSeed");

    EventCache cache{};
    TrackList_t accepted{};
    /// index in seedContainer of the seed of every accepted track
    std::vector<std::size_t> acceptedSeeds{};
    for (auto [s, seed] : std::views::enumerate(*seedContainer)) {
        const Prediction_t& pred = preds[s];
        SeedInfo info{};
        Decision decision{Decision::Overlap};
        if (!seed.hasOverlap()) {
            decision = pred ? makeTrack(ctx, tgContext, mfContext, calContext, seed, *pred, cache, accepted,
                                        auxMeasContainer, info)
                            : Decision::NoPrediction;
        }
        if (decision == Decision::Accepted) {
            seed.triggerOverlapMarker();
            acceptedSeeds.push_back(s);
            m_nFallback += info.usedFallback;
            ++m_refitCounts[toIdx(info.refit)];
        }
        ++m_decisions[toIdx(decision)];
        ATH_MSG_DEBUG("Seed " << s << " (" << seed.segments().size() << " segments, " << seed.nStations()
                      << " stations): " << kDecisionNames[toIdx(decision)]
                      << (pred ? std::format(", pred q*pT {:.2f} GeV eta {:.3f} phi {:.3f} sigma(q/p) {:.4f}",
                                             pred->ptq, pred->eta, pred->phi, pred->sigmaQOverP)
                               : std::string{}));
        if (m_dump.is_open()) {
            dumpSeed(ctx, s, seed, pred, decision, info);
        }
    }
    ++m_nEvents;
    // parentSeed: the index of the track's seed in the written seed container. The seeds with a triggered overlap
    // marker are removed from it below; an accepted seed never has one, but a seed before it may be removed (e.g. a
    // rejected main seed whose variant became a track)
    std::vector<std::size_t> writtenIndex(seedContainer->size(), 0);
    std::size_t nWritten{0};
    for (auto [s, seed] : std::views::enumerate(*seedContainer)) {
        writtenIndex[s] = nWritten;
        nWritten += !seed.hasOverlap();
    }
    // All dynamic columns are declared while the output is empty: ensureDynamicColumns does not size a column it
    // adds to a non-empty container, and fitted (Refit) and regressed tracks do not have the same columns
    for (const auto& trackCont : accepted) {
        cacheTrkContainer.ensureDynamicColumns(*trackCont);
    }
    for (const auto& [trackCont, seedIdx] : std::views::zip(accepted, acceptedSeeds)) {
        auto destProxy = cacheTrkContainer.getTrack(cacheTrkContainer.addTrack());
        destProxy.copyFrom(trackCont->getTrack(0));
        destProxy.component<std::size_t, Acts::hashString("parentSeed")>() = writtenIndex[seedIdx];
    }
    auto [rBegin, rEnd] = std::ranges::remove_if(*seedContainer, &MsTrackSeed::hasOverlap);
    seedContainer->erase(rBegin, rEnd);
    if (!m_msTrkSeedKey.empty()) {
        SG::WriteHandle writeHandleSeed{m_msTrkSeedKey, ctx};
        ATH_CHECK(writeHandleSeed.record(std::move(seedContainer)));
    }
    auto ctc = std::make_unique<ActsTrk::TrackContainer>(
        Acts::ConstVectorTrackContainer{std::move(cacheTrkContainer.container())},
        Acts::ConstVectorMultiTrajectory{std::move(cacheTrkContainer.trackStateContainer())});
    SG::WriteHandle writeHandle{m_writeKey, ctx};
    ATH_CHECK(writeHandle.record(std::move(ctc)));
    return StatusCode::SUCCESS;
}

StatusCode MlMsTrackFindingAlg::regressSeeds(const EventContext& ctx, const MsTrackSeedContainer& seeds,
                                             std::vector<Prediction_t>& preds) const {
    preds.assign(seeds.size(), std::nullopt);
    if (seeds.empty()) {
        return StatusCode::SUCCESS;
    }
    const MuonML::SegmentEdgeGraphData* graphData{nullptr};
    ATH_CHECK(SG::get(graphData, m_graphKey, ctx));
    const MuonML::TrackGraph::GraphIndex index{*graphData, m_regressor->nodeFeatureNames(),
                                              m_regressor->edgeFeatureNames()};
    if (!index.valid()) {
        if (m_nWithoutGraph++ == 0) {
            ATH_MSG_WARNING("The segment graph '" << m_graphKey.key() << "' does not match the regressor's node or "
                            "edge features: no seed becomes a track. Reported once.");
        }
        return StatusCode::SUCCESS;
    }
    MuonML::TrackGraphBatch batch;
    std::vector<long> graphOf(seeds.size(), -1);
    for (std::size_t s = 0; s < seeds.size(); ++s) {
        const auto graphId = static_cast<long>(batch.nGraphs);
        if (MuonML::TrackGraph::appendCandidate(index, seeds[s].segments(), m_regOptions, batch)) {
            graphOf[s] = graphId;
        }
    }
    if (batch.nGraphs == 0) {
        return StatusCode::SUCCESS;
    }
    std::vector<MuonML::TrackGraphPrediction> out;
    ATH_CHECK(m_regressor->predict(ctx, batch, out));
    if (out.size() != batch.nGraphs) {
        ATH_MSG_ERROR("The track regressor returned " << out.size() << " predictions for " << batch.nGraphs << " graphs");
        return StatusCode::FAILURE;
    }
    for (std::size_t s = 0; s < seeds.size(); ++s) {
        if (graphOf[s] >= 0) {
            preds[s] = out[graphOf[s]];
        }
    }
    return StatusCode::SUCCESS;
}

MlMsTrackFindingAlg::Decision MlMsTrackFindingAlg::makeTrack(const EventContext& ctx,
                                                             const Acts::GeometryContext& tgContext,
                                                             const Acts::MagneticFieldContext& mfContext,
                                                             const Acts::CalibrationContext& calContext,
                                                             const MsTrackSeed& seed,
                                                             const MuonML::TrackGraphPrediction& pred,
                                                             EventCache& cache,
                                                             TrackList_t& accepted,
                                                             PseudoMeasHandle_t* auxMeasContainer,
                                                             SeedInfo& info) const {
    const auto segments = seed.segments();
    if (segments.empty()) {
        return Decision::NoStates;
    }
    if (!std::isfinite(pred.ptq) || !std::isfinite(pred.eta) || !std::isfinite(pred.phi) ||
        std::isnan(pred.sigmaQOverP)) {
        return Decision::NoPrediction;
    }
    if (m_minPt.value() > 0. && pred.pt() < m_minPt.value()) {
        return Decision::LowPt;
    }
    if (m_maxDEta.value() > 0.) {
        double window = m_maxDEta.value();
        if (m_dEtaPtScale.value() > 0. && pred.pt() > 0.) {
            window = std::max(window, m_dEtaPtScale.value() / pred.pt());
        }
        if (std::abs(pred.eta - innermostSegment(segments)->position().eta()) > window) {
            return Decision::DeltaEta;
        }
    }
    const double p = (pred.p() + m_momentumOffset.value()) * Acts::UnitConstants::GeV;
    if (!std::isfinite(p) || p <= 100._MeV) {
        return Decision::LowPt;
    }
    const double qOverP = pred.charge() / p;
    if (m_maxRelSigma.value() > 0. && pred.sigmaQOverP > 0.f &&
        pred.sigmaQOverP / Acts::UnitConstants::GeV > m_maxRelSigma.value() * std::abs(qOverP)) {
        return Decision::Sigma;
    }
    if (m_maxShared.value() >= 0) {
        const auto nShared = std::ranges::count_if(segments, [&cache](const xAOD::MuonSegment* seg) {
            return cache.segments.contains(seg);
        });
        if (nShared > m_maxShared.value()) {
            return Decision::SharedSegments;
        }
    }
    MeasVec_t measurements = collectMeasurements(seed);
    if (measurements.empty()) {
        return Decision::NoStates;
    }
    if (m_maxSharedHitFrac.value() >= 0.) {
        const auto nShared = std::ranges::count_if(measurements, [&cache](const xAOD::UncalibratedMeasurement* meas) {
            return cache.measurements.contains(meas);
        });
        if (nShared > m_maxSharedHitFrac.value() * measurements.size()) {
            return Decision::SharedHits;
        }
    }
    if (m_removeDuplicates) {
        for (const auto& [accCharge, accEta, accPhi] : cache.kinematics) {
            if (accCharge == pred.charge() && std::abs(accEta - pred.eta) < m_dupMaxDEta.value() &&
                std::abs(CxxUtils::wrapToPi(accPhi - pred.phi)) < m_dupMaxDPhi.value()) {
                return Decision::Duplicate;
            }
        }
    }
    // sigma(q/p) of the covariance: the regressor's, or MomentumResolution * |q/p| for models without one
    const double sigQoP = pred.hasSigmaQOverP() ? pred.sigmaQOverP / Acts::UnitConstants::GeV
                                                : m_momentumRes.value() * std::abs(qOverP);
    std::optional<Acts::BoundTrackParameters> startPars = startParameters(ctx, tgContext, seed, pred, qOverP,
                                                                          sigQoP, info.usedFallback);
    if (!startPars) {
        return Decision::NoStartPars;
    }
    if (info.usedFallback && m_fallbackMinPt.value() > 0. && pred.pt() < m_fallbackMinPt.value()) {
        return Decision::FallbackPt;
    }

    auto candidate = std::make_unique<ActsTrk::MutableTrackContainer>(Acts::VectorTrackContainer{},
                                                                      Acts::VectorMultiTrajectory{});
    candidate->addColumn<std::vector<const xAOD::MuonSegment*>>("muonSegLinks");
    auto track = candidate->makeTrack();
    const std::size_t nDim = fillTrackStates(tgContext, *startPars, measurements, track);
    track.linkForward();
    track.setParticleHypothesis(Acts::ParticleHypothesis::muon());
    track.setReferenceSurface(startPars->referenceSurface().getSharedPtr());
    track.parameters() = startPars->parameters();
    track.covariance() = *startPars->covariance();
    track.nMeasurements() = measurements.size();
    track.chi2() = 0.f;
    track.nDoF() = nDim > 5 ? nDim - 5 : 1;

    // stations with precision hits: the refitted track must keep them all
    info.nStations = m_summaryTool->countMuonStations(ctx, track);
    // the track is accepted: the refit can only change its parameters and states
    std::unique_ptr<ActsTrk::MutableTrackContainer> refitted{};
    if (m_refit) {
        refitted = refitTrack(ctx, tgContext, mfContext, calContext, seed, *startPars, sigQoP, *auxMeasContainer, info);
        if (refitted) {
            refitted->addColumn<std::vector<const xAOD::MuonSegment*>>("muonSegLinks");
        }
    }
    ActsTrk::MutableTrackContainer& source = refitted ? *refitted : *candidate;
    auto outTrack = source.getTrack(0);
    if (!expressAtCaloExit(ctx, outTrack)) {
        return Decision::CaloExit;
    }
    auto& segLinks = outTrack.component<std::vector<const xAOD::MuonSegment*>>("muonSegLinks");
    segLinks.insert_range(segLinks.end(), segments);

    cache.measurements.insert(measurements.begin(), measurements.end());
    cache.segments.insert(segments.begin(), segments.end());
    cache.kinematics.push_back({static_cast<float>(pred.charge()), pred.eta, pred.phi});
    if (msgLvl(MSG::VERBOSE)) {
        ATH_MSG_VERBOSE("New track with " << measurements.size() << " measurements, " << info.nStations << " stations"
                        << (refitted ? " (refitted)" : "") << "\n" << m_summaryTool->makeSummary(ctx, outTrack));
    }
    accepted.push_back(refitted ? std::move(refitted) : std::move(candidate));
    return Decision::Accepted;
}

std::optional<Acts::BoundTrackParameters> MlMsTrackFindingAlg::startParameters(const EventContext& ctx,
                                                                              const Acts::GeometryContext& /*tgContext*/,
                                                                              const MsTrackSeed& seed,
                                                                              const MuonML::TrackGraphPrediction& pred,
                                                                              double qOverP, double sigQoP,
                                                                              bool& usedFallback) const {
    usedFallback = false;
    Acts::Result<Acts::BoundTrackParameters> estimate = m_seedingTool->estimateStartParameters(ctx, seed);
    if (estimate.ok()) {
        Acts::BoundVector values = estimate->parameters();
        if (m_useRegressedDirection) {
            values[Acts::eBoundPhi] = pred.phi;
            values[Acts::eBoundTheta] = Acts::AngleHelpers::thetaFromEta<double>(pred.eta);
        }
        values[Acts::eBoundQOverP] = qOverP;
        Acts::BoundMatrix cov = estimate->covariance() ? *estimate->covariance() : Acts::BoundMatrix::Identity();
        cov.row(Acts::eBoundQOverP).setZero();
        cov.col(Acts::eBoundQOverP).setZero();
        cov(Acts::eBoundQOverP, Acts::eBoundQOverP) = Acts::square(sigQoP);
        return Acts::BoundTrackParameters{estimate->referenceSurface().getSharedPtr(), values, cov,
                                          Acts::ParticleHypothesis::muon()};
    }
    ATH_MSG_DEBUG("The seeding tool gives no start parameters" << (m_allowFallbackStart ? ": fallback" : ""));
    if (!m_allowFallbackStart) {
        return std::nullopt;
    }
    usedFallback = true;
    const Amg::Vector3D pos = innermostSegment(seed.segments())->position();
    Acts::BoundMatrix cov{Acts::BoundMatrix::Zero()};
    cov(Acts::eBoundLoc0, Acts::eBoundLoc0) = Acts::square(m_fallbackSigmaPos * Acts::UnitConstants::mm);
    cov(Acts::eBoundLoc1, Acts::eBoundLoc1) = Acts::square(m_fallbackSigmaPos * Acts::UnitConstants::mm);
    cov(Acts::eBoundPhi, Acts::eBoundPhi) = Acts::square(m_fallbackSigmaPhi.value());
    cov(Acts::eBoundTheta, Acts::eBoundTheta) = Acts::square(m_fallbackSigmaTheta.value());
    cov(Acts::eBoundQOverP, Acts::eBoundQOverP) = Acts::square(sigQoP);
    cov(Acts::eBoundTime, Acts::eBoundTime) = Acts::square(25._ns);   // one bunch crossing
    return Acts::BoundTrackParameters::createCurvilinear(ActsTrk::convertPosToActs(pos, pos.mag() / Gaudi::Units::c_light),
                                                         pred.phi, Acts::AngleHelpers::thetaFromEta<double>(pred.eta),
                                                         qOverP, cov,
                                                         Acts::ParticleHypothesis::muon());
}

std::unique_ptr<ActsTrk::MutableTrackContainer> MlMsTrackFindingAlg::refitTrack(const EventContext& ctx,
                                                                                const Acts::GeometryContext& tgContext,
                                                                                const Acts::MagneticFieldContext& mfContext,
                                                                                const Acts::CalibrationContext& calContext,
                                                                                const MsTrackSeed& seed,
                                                                                const Acts::BoundTrackParameters& startPars,
                                                                                double sigQoP,
                                                                                PseudoMeasHandle_t& auxMeasContainer,
                                                                                SeedInfo& info) const {
    const MeasVec_t measurements = fitMeasurements(tgContext, startPars, seed, auxMeasContainer);
    std::unique_ptr<ActsTrk::MutableTrackContainer> fit = m_trackFitTool->fit(measurements, startPars, tgContext, mfContext,
                                                                              calContext, &startPars.referenceSurface());
    if (!fit || fit->size() == 0ul) {
        info.refit = RefitStatus::FitFailed;
        ATH_MSG_DEBUG("Refit failed: the regressed track is kept");
        return nullptr;
    }
    auto track = fit->getTrack(0);
    info.refitQOverP = track.qOverP() * Acts::UnitConstants::GeV;
    const std::size_t nFitStations = m_summaryTool->countMuonStations(ctx, track);
    if (nFitStations < info.nStations) {
        info.refit = RefitStatus::LostStations;
        ATH_MSG_DEBUG("Refit with " << nFitStations << " instead of " << info.nStations
                      << " stations: the regressed track is kept");
        return nullptr;
    }
    if (m_refitMaxPull.value() > 0. &&
        !(std::abs(track.qOverP() - startPars.parameters()[Acts::eBoundQOverP]) <= m_refitMaxPull.value() * sigQoP)) {
        info.refit = RefitStatus::Pull;
        ATH_MSG_DEBUG("Refit q/p " << track.qOverP() << " vs regressed " << startPars.parameters()[Acts::eBoundQOverP]
                      << " (sigma " << sigQoP << "): the regressed track is kept");
        return nullptr;
    }
    info.refit = RefitStatus::Used;
    ATH_MSG_VERBOSE("Refit: chi2/nDoF " << track.chi2() << "/" << track.nDoF() << ", q/p " << track.qOverP()
                    << " vs regressed " << startPars.parameters()[Acts::eBoundQOverP]);
    return fit;
}

MlMsTrackFindingAlg::MeasVec_t MlMsTrackFindingAlg::fitMeasurements(const Acts::GeometryContext& tgContext,
                                                                     const Acts::BoundTrackParameters& startPars,
                                                                     const MsTrackSeed& seed,
                                                                     PseudoMeasHandle_t& auxMeasContainer) const {
    // same as MsTrackFindingAlg::collectMeasurements
    MeasVec_t pickedMeas{};
    pickedMeas.reserve(seed.nMeasurements());
    std::uint8_t nPhiMeasurements{0};
    AmgSymMatrix(1) phiCov{Acts::square(1._cm)};
    for (const xAOD::MuonSegment* segment : seed.segments()) {
        m_calibTool->stampSignsOnMeasurements(tgContext, *segment);
        for (std::size_t m = 0; m < nMeasurements(*segment); ++m) {
            const xAOD::UncalibratedMeasurement* meas = getMeasurement(*segment, m);
            if (meas->type() == xAOD::UncalibMeasType::Other || isOutlierMeasurement(*segment, m)) {
                continue;
            }
            pickedMeas.push_back(meas);
            switch (meas->numDimensions()) {
                case 1: {
                    const auto* muonMeas{dynamic_cast<const xAOD::MuonMeasurement*>(meas)};
                    if (muonMeas != nullptr &&
                        (muonMeas->measuresPhi() || (muonMeas->type() == xAOD::UncalibMeasType::MMClusterType &&
                                                     m_idHelperSvc->mmIdHelper().isStereo(muonMeas->identify())))) {
                        ++nPhiMeasurements;
                        phiCov(0, 0) = std::max(phiCov(0, 0), 1. * meas->localCovariance<1>()(0, 0));
                    }
                    break;
                }
                case 0:
                case 2:
                    ++nPhiMeasurements;
                    phiCov(0, 0) = std::max(phiCov(0, 0), 1. * meas->localCovariance<2>()(Acts::eBoundLoc1, Acts::eBoundLoc1));
                    break;
                default:
                    break;
            }
        }
    }
    if (nPhiMeasurements < 2 && !pickedMeas.empty()) {
        const Amg::Vector3D startPos = startPars.position(tgContext);
        const Amg::Vector3D startDir = startPars.direction();
        const Acts::Transform3& startTrf{startPars.referenceSurface().localToGlobalTransform(tgContext)};
        const Amg::Vector3D locDir = startTrf.inverse().linear() * startDir;
        const Amg::Vector3D locPos = startTrf.inverse() * startPos;
        const Amg::Vector3D firstM = xAOD::muonSurface(pickedMeas.front()).intersect(tgContext, startPos, startDir).closest().position();
        const Amg::Vector3D lastM = xAOD::muonSurface(pickedMeas.back()).intersect(tgContext, startPos, startDir).closest().position();
        auto bounds = std::make_shared<Acts::RectangleBounds>(10._m, 10. * std::sqrt(phiCov(0, 0)));
        auto firstSurface = Acts::Surface::makeShared<Acts::PlaneSurface>(
            startTrf * Amg::getTranslate3D(locPos + 0.5 * (firstM - startPos).dot(startDir) * locDir), bounds);
        auto lastSurface = Acts::Surface::makeShared<Acts::PlaneSurface>(
            startTrf * Amg::getTranslate3D(locPos + (8._mm + (lastM - startPos).dot(startDir)) * locDir), bounds);
        constexpr auto calibIdx = ActsTrk::detail::MeasurementCalibratorBase::ProjectorType::e1DimRotNoTime;
        pickedMeas.push_back(auxMeasContainer.newMeasurement<1>(firstSurface, calibIdx, phiCov));
        pickedMeas.push_back(auxMeasContainer.newMeasurement<1>(lastSurface, calibIdx, phiCov));
    }
    return pickedMeas;
}

MlMsTrackFindingAlg::MeasVec_t MlMsTrackFindingAlg::collectMeasurements(const MsTrackSeed& seed) const {
    MeasVec_t measurements{};
    measurements.reserve(seed.nMeasurements());
    for (const xAOD::MuonSegment* segment : seed.segments()) {
        for (std::size_t m = 0; m < nMeasurements(*segment); ++m) {
            const xAOD::UncalibratedMeasurement* meas = getMeasurement(*segment, m);
            if (meas->type() == xAOD::UncalibMeasType::Other || isOutlierMeasurement(*segment, m)) {
                continue;
            }
            measurements.push_back(meas);
        }
    }
    return measurements;
}

std::size_t MlMsTrackFindingAlg::fillTrackStates(const Acts::GeometryContext& tgContext,
                                                 const Acts::BoundTrackParameters& startPars,
                                                 MeasVec_t& measurements,
                                                 ActsTrk::MutableTrackContainer::TrackProxy track) const {
    // the states in the order of the measurement surfaces along the start direction (straight line); a surface that
    // the line does not cross goes last
    const Amg::Vector3D startPos = startPars.position(tgContext);
    const Amg::Vector3D startDir = startPars.direction();
    std::ranges::sort(measurements, {}, [&](const xAOD::UncalibratedMeasurement* meas) {
        const Acts::Intersection3D isect = xAOD::muonSurface(meas).intersect(tgContext, startPos, startDir,
                                                                             Acts::BoundaryTolerance::Infinite()).closest();
        return isect.isValid() ? isect.pathLength() : std::numeric_limits<double>::max();
    });
    // measurement-only states, as ActsTrk::SeedToTrackCnvAlg makes for seed tracks: the regressed track has no
    // trajectory (the refit makes one), so its states carry no parameters
    std::size_t nDim{0};
    for (const xAOD::UncalibratedMeasurement* meas : measurements) {
        auto state = track.appendTrackState(Acts::TrackStatePropMask::None);
        state.setReferenceSurface(xAOD::muonSurface(meas).getSharedPtr());
        state.setUncalibratedSourceLink(ActsTrk::detail::xAODUncalibMeasCalibrator::pack(meas));
        state.typeFlags().setIsMeasurement();
        nDim += meas->numDimensions() > 0 ? meas->numDimensions() : 2;
    }
    return nDim;
}

bool MlMsTrackFindingAlg::expressAtCaloExit(const EventContext& ctx,
                                            ActsTrk::MutableTrackContainer::TrackProxy track) const {
    if (!m_expressAtMsEntrance) {
        return true;
    }
    const Acts::BoundTrackParameters startPars = track.createParametersAtReference();
    const Acts::TrackingVolume* msEntrance = m_trackingGeometrySvc->getEnvelope(ActsTrk::SystemEnvelope::CaloExit);
    auto parsAtEntrance = m_extrapolationTool->propagate(ctx, startPars, *msEntrance,
                                                         ActsTrk::IExtrapolationTool::VolumeAbort::atEntrance,
                                                         Acts::Direction::Backward());
    if (!parsAtEntrance.ok() ||
        parsAtEntrance->referenceSurface().geometryId().withBoundary(0) != msEntrance->geometryId()) {
        ++m_nCaloExitFailed;
        ATH_MSG_DEBUG("Failed to extrapolate " << startPars << " to the calorimeter exit");
        return m_ignoreFailedMsEntrance;
    }
    track.setReferenceSurface(parsAtEntrance->referenceSurface().getSharedPtr());
    track.parameters() = parsAtEntrance->parameters();
    track.covariance() = (*parsAtEntrance->covariance());
    return true;
}

void MlMsTrackFindingAlg::dumpSeed(const EventContext& ctx, std::size_t seedIdx, const MsTrackSeed& seed,
                                   const Prediction_t& pred, Decision decision, const SeedInfo& info) const {
    const auto segments = seed.segments();
    // truth owner: the particle with most segments of the seed
    std::unordered_map<const xAOD::TruthParticle*, unsigned> counts{};
    for (const xAOD::MuonSegment* seg : segments) {
        if (const xAOD::TruthParticle* part = getTruthMatchedParticle(*seg)) {
            ++counts[part];
        }
    }
    const xAOD::TruthParticle* owner{nullptr};
    unsigned nOwner{0};
    for (const auto& [part, n] : counts) {
        if (n > nOwner || (n == nOwner && owner && part->pt() > owner->pt())) {
            owner = part;
            nOwner = n;
        }
    }
    const xAOD::MuonSegment* inner = segments.empty() ? nullptr : innermostSegment(segments);
    const double innerEta = inner ? inner->position().eta() : 0.;
    const double innerPhi = inner ? inner->position().phi() : 0.;
    std::string segIdx{}, segCh{};
    for (const xAOD::MuonSegment* seg : segments) {
        segIdx += std::format("{}{}", segIdx.empty() ? "" : ";", seg->index());
        segCh += std::format("{}{}", segCh.empty() ? "" : ";", printID(*seg));
    }
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    const std::string line = std::format(
        "{} {} {} {} {} {} {:.4f} {:.4f} {:.4f} {:.6f} {:.4f} {:.4f} {:.4f} {} {} {} {} {} {:.3f} {:.4f} {:.4f} {} {} {} {} {:.6f}\n",
        ctx.eventID().event_number(), seedIdx, segments.size(), seed.nStations(), static_cast<int>(seed.location()),
        pred.has_value() ? 1 : 0, pred ? pred->ptq : nan, pred ? pred->eta : nan, pred ? pred->phi : nan,
        pred ? pred->sigmaQOverP : nan, innerEta, innerPhi, pred ? std::abs(pred->eta - innerEta) : nan,
        toIdx(decision), info.usedFallback ? 1 : 0, info.nStations, nOwner, owner ? HepMC::uniqueID(owner) : -1,
        owner ? owner->pt() / Gaudi::Units::GeV : nan, owner ? owner->eta() : nan, owner ? owner->phi() : nan,
        owner ? static_cast<int>(owner->charge()) : 0, segIdx.empty() ? "-" : segIdx, segCh.empty() ? "-" : segCh,
        toIdx(info.refit), info.refit != RefitStatus::NotTried && info.refit != RefitStatus::FitFailed ? info.refitQOverP : nan);
    std::lock_guard lock{m_dumpMutex};
    m_dump << line;
}

}  // namespace MuonR4
