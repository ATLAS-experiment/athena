/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "TrackCandidateDumperAlg.h"

#include "Acts/Utilities/VectorHelpers.hpp"
#include "ActsGeometryInterfaces/GeometryDefs.h"
#include "GaudiKernel/SystemOfUnits.h"
#include "GeoModelHelpers/StringUtils.h"
#include "MuonStationIndex/MuonStationIndex.h"
#include "MuonTesterTree/EventHashBranch.h"
#include "MuonTrackEvent/MsTrackSeed.h"
#include "MuonTruthHelpers/MuonSimHitHelpers.h"
#include "StoreGate/ReadHandle.h"
#include "xAODMuonSimHit/MuonSimHit.h"
#include "xAODTruth/TruthParticle.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <span>
#include <unordered_map>
#include <utility>

namespace MuonR4 {

namespace {
using Particle = const xAOD::TruthParticle*;
constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();

using SegmentSpan = std::span<const xAOD::MuonSegment* const>;

/// The particle's earliest sim hit (in time) among the given segments and the segment holding it;
/// {nullptr, nullptr} if none
std::pair<const xAOD::MuonSimHit*, const xAOD::MuonSegment*> firstHit(Particle part, SegmentSpan segments) {
  const xAOD::MuonSimHit* first{nullptr};
  const xAOD::MuonSegment* firstSeg{nullptr};
  for (const xAOD::MuonSegment* seg : segments) {
    for (const xAOD::MuonSimHit* hit : MuonR4::getMatchingSimHits(*seg)) {
      if (MuonR4::getTruthMatchedParticle(*hit) != part) continue;
      if (!first || hit->globalTime() < first->globalTime()) {
        first = hit;
        firstSeg = seg;
      }
    }
  }
  return {first, firstSeg};
}

/// Momentum [GeV] at a sim hit. kineticEnergy() is the G4 kinetic energy T (not the total
/// energy), hence p = sqrt(T * (T + 2m))
double hitMomentum(const xAOD::MuonSimHit& hit) {
  const double ekin = hit.kineticEnergy();
  const double mass = hit.mass();
  return std::sqrt(ekin * (ekin + 2. * mass)) / Gaudi::Units::GeV;
}

/// Momentum [GeV] of the particle at its earliest sim hit among the given segments, -1 if none
double momentumAtFirstHit(Particle part, SegmentSpan segments) {
  const xAOD::MuonSimHit* first = firstHit(part, segments).first;
  return first ? hitMomentum(*first) : -1.;
}

/// Order-independent key of a segment set
using SegmentKey = std::set<const xAOD::MuonSegment*>;
SegmentKey segmentKey(const std::vector<const xAOD::MuonSegment*>& segments) {
  return SegmentKey{segments.begin(), segments.end()};
}
}  // namespace

StatusCode TrackCandidateDumperAlg::initialize() {
  const auto opt = MuonML::TrackGraph::parseOptions(m_graphSpec.value());
  if (!opt) {
    ATH_MSG_ERROR("Malformed GraphDefinition '" << m_graphSpec.value()
                  << "', expected seed|component/classifier|all/<min edge score>/<drop isolated 0|1>");
    return StatusCode::FAILURE;
  }
  if (opt->nodes != MuonML::TrackGraph::NodeSet::Seed) {
    ATH_MSG_ERROR("GraphDefinition: only the 'seed' node set is supported (one graph per candidate)");
    return StatusCode::FAILURE;
  }
  m_opt = *opt;
  if (m_nodeFeatureNames.value().size() != MuonML::TrackGraphBatch::kNodeFeatures ||
      m_edgeFeatureNames.value().size() != MuonML::TrackGraphBatch::kEdgeFeatures) {
    ATH_MSG_ERROR("NodeFeatureNames / EdgeFeatureNames need " << MuonML::TrackGraphBatch::kNodeFeatures << " / "
                  << MuonML::TrackGraphBatch::kEdgeFeatures << " names");
    return StatusCode::FAILURE;
  }
  if (m_opt.edges == MuonML::TrackGraph::EdgeMode::AllPairs &&
      m_edgeFeatureNames.value() != MuonML::v1EdgeFeatureNames()) {
    ATH_MSG_ERROR("GraphDefinition with all-pairs edges recomputes the v1 edge features only: set "
                  "EdgeFeatureNames to the v1 set, or use the classifier's edges");
    return StatusCode::FAILURE;
  }
  ATH_CHECK(m_candidateKey.initialize());
  ATH_CHECK(m_graphKey.initialize());
  ATH_CHECK(m_segmentKey.initialize());
  ATH_CHECK(m_trackKey.initialize());
  ATH_CHECK(m_geoCtxKey.initialize(m_isMC.value()));
  if (m_isMC.value()) ATH_CHECK(detStore()->retrieve(m_detMgr));
  ATH_CHECK(m_stdSeeder.retrieve(EnableTool{!m_stdSeeder.empty()}));
  for (const std::string& name : m_nodeFeatureNames.value()) m_nodeFeat.push_back(&m_tree.newVector<float>("node_" + name));
  for (const std::string& name : m_edgeFeatureNames.value()) m_edgeFeat.push_back(&m_tree.newVector<float>("edge_" + name));
  m_tree.addBranch(std::make_shared<MuonVal::EventHashBranch>(m_tree.tree()));
  ATH_CHECK(m_tree.init(this));
  ATH_MSG_INFO("Dumping track candidates as '" << MuonML::TrackGraph::toString(m_opt) << "' graphs"
               << (m_stdSeeder.empty() ? "" : ", plus the seeds of " + m_stdSeeder.name() + " (source 1)")
               << "; edge features: " << GeoStrUtils::chainUp(m_edgeFeatureNames.value(), ", ")
               << (m_edgeFeatureNames.value() == MuonML::v1EdgeFeatureNames() ? " (v1 set)"
                                                                                  : " (the edge classifier's own)"));
  return StatusCode::SUCCESS;
}

TrackCandidateDumperAlg::HitTruth TrackCandidateDumperAlg::hitTruth(const ActsTrk::GeometryContext& gctx,
                                                                   const xAOD::MuonSimHit& hit) {
  HitTruth out;
  out.p = hitMomentum(hit);
  // sim hits are expressed in the frame of their tube (MDT) or gas gap (others), as in
  // MuonPRDTestR4/SimHitTester: the Identifier overload would give the tube layer for an MDT
  const Identifier id = hit.identify();
  const MuonGMR4::MuonReadoutElement* re = m_detMgr->getReadoutElement(id);
  const IdentifierHash trfHash = re->detectorType() == ActsTrk::DetectorType::Mdt ? re->measurementHash(id)
                                                                                  : re->layerHash(id);
  const Acts::Transform3& trf = re->localToGlobalTransform(gctx, trfHash);
  out.pos = trf * xAOD::toEigen(hit.localPosition());
  out.dir = trf.linear() * xAOD::toEigen(hit.localDirection());
  return out;
}

StatusCode TrackCandidateDumperAlg::standardCandidates(const EventContext& ctx, std::vector<Candidate>& out) const {
  std::vector<MsTrackSeed> seeds;
  ATH_CHECK(m_stdSeeder->findTrackSeeds(ctx, seeds));
  out.reserve(out.size() + seeds.size());
  for (const MsTrackSeed& seed : seeds) {
    Candidate cand;
    cand.source = 1;
    cand.segments.assign(seed.segments().begin(), seed.segments().end());
    cand.barrel = seed.location() == MsTrackSeed::Location::Barrel;
    const auto pars = m_stdSeeder->estimateStartParameters(ctx, seed);
    cand.startParsOk = pars.ok();
    if (pars.ok()) {
      cand.startQOverP = pars->qOverP();
      cand.startEta = Acts::VectorHelpers::eta(*pars);
      cand.startPhi = pars->phi();
    }
    out.push_back(std::move(cand));
  }
  return StatusCode::SUCCESS;
}

StatusCode TrackCandidateDumperAlg::execute(const EventContext& ctx) {
  const MuonML::TrackCandidateData* candData{nullptr};
  const MuonML::SegmentEdgeGraphData* graphData{nullptr};
  const xAOD::MuonSegmentContainer* segments{nullptr};
  const ActsTrk::TrackContainer* tracks{nullptr};
  ATH_CHECK(SG::get(candData, m_candidateKey, ctx));
  ATH_CHECK(SG::get(graphData, m_graphKey, ctx));
  ATH_CHECK(SG::get(segments, m_segmentKey, ctx));
  ATH_CHECK(SG::get(tracks, m_trackKey, ctx));
  const ActsTrk::GeometryContext* gctx{nullptr};
  ATH_CHECK(SG::get(gctx, m_geoCtxKey, ctx));
  ++m_events;

  // the classifier graph: its node features and (by default) its own edge features, not recomputed
  const MuonML::TrackGraph::GraphIndex index{*graphData, m_nodeFeatureNames.value(), m_edgeFeatureNames.value()};
  if (!index.valid()) {
    if (m_noGraph++ == 0) {
      ATH_MSG_WARNING("The segment graph does not provide NodeFeatureNames / EdgeFeatureNames: no candidate "
                      "graphs. The edge classifier's edge features are: "
                      << GeoStrUtils::chainUp(graphData->edgeFeatureNames, ", ")
                      << ". Reported once.");
    }
  }

  // ---- the candidates: source 0 (ML seeder, fitted by MsTrackFindingAlg), source 1 (standard)
  std::vector<Candidate> cands;
  cands.reserve(candData->size());
  std::size_t nFitted = 0;
  for (const MuonML::TrackCandidate& in : *candData) {
    Candidate cand;
    cand.segments = in.segments;
    cand.barrel = in.barrel;
    cand.startParsOk = in.startParsOk;
    cand.startQOverP = in.startQOverP;
    cand.startEta = in.startEta;
    cand.startPhi = in.startPhi;
    cand.fitted = in.fitMarker && *in.fitMarker;
    cand.hasPrediction = in.hasPrediction;
    cand.predPtq = in.predPtq;
    cand.predEta = in.predEta;
    cand.predPhi = in.predPhi;
    nFitted += cand.fitted;
    cands.push_back(std::move(cand));
  }
  const std::size_t nMl = cands.size();
  if (!m_stdSeeder.empty()) {
    ATH_CHECK(standardCandidates(ctx, cands));
    std::map<SegmentKey, std::int16_t> mlKeys;
    for (std::size_t c = 0; c < nMl; ++c) mlKeys.emplace(segmentKey(cands[c].segments), static_cast<std::int16_t>(c));
    for (std::size_t c = nMl; c < cands.size(); ++c) {
      const auto it = mlKeys.find(segmentKey(cands[c].segments));
      if (it != mlKeys.end()) {
        cands[c].duplicateOf = it->second;
        ++m_stdDuplicates;
      }
    }
    m_stdCandidates += cands.size() - nMl;
  }

  // truth: segments of every particle in the event (completeness, momentum at the first MS hit)
  std::unordered_map<Particle, std::vector<const xAOD::MuonSegment*>> particleSegments;
  if (m_isMC.value()) {
    for (const xAOD::MuonSegment* seg : *segments) {
      if (Particle part = MuonR4::getTruthMatchedParticle(*seg)) {
        particleSegments[part].push_back(seg);
      }
    }
  }
  std::unordered_map<Particle, int16_t> truthIndex;

  // per segment: truth of its own particle at its earliest sim hit in the segment (a segment is a
  // node of many candidates: computed once per event)
  std::unordered_map<const xAOD::MuonSegment*, NodeTruth> nodeTruthCache;
  const auto nodeTruth = [&](const xAOD::MuonSegment* seg) -> NodeTruth {
    if (!m_isMC.value()) return NodeTruth{};
    const auto [it, inserted] = nodeTruthCache.try_emplace(seg);
    if (inserted) {
      if (Particle part = MuonR4::getTruthMatchedParticle(*seg)) {
        if (const xAOD::MuonSimHit* hit = firstHit(part, SegmentSpan{&seg, 1}).first) {
          const HitTruth truth = hitTruth(*gctx, *hit);
          it->second.p = truth.p;
          it->second.qOverP = part->charge() / truth.p;
          it->second.eta = truth.dir.eta();
          it->second.phi = truth.dir.phi();
        }
      }
    }
    return it->second;
  };

  // fit outcome: the k-th fitted ML candidate gave the k-th track
  const bool tracksMatch = nFitted == tracks->size();
  if (!tracksMatch && m_trackMismatchEvents++ == 0) {
    ATH_MSG_WARNING("Event " << ctx.eventID().event_number() << ": " << nFitted << " fitted candidates but "
                    << tracks->size() << " tracks; the fitted parameters are left empty in such events. "
                    "Reported once, counted in finalize.");
  }
  std::size_t trackIdx = 0;

  MuonML::TrackGraphBatch batch;
  MuonML::TrackGraph::CandidateStats stats;
  std::vector<float> edgeScores;
  for (std::size_t c = 0; c < cands.size(); ++c) {
    const Candidate& cand = cands[c];
    ++m_candidates;
    std::set<Muon::MuonStationIndex::StIndex> stations;
    for (const xAOD::MuonSegment* seg : cand.segments) {
      stations.insert(Muon::MuonStationIndex::toStationIndex(seg->chamberIndex()));
    }
    m_candNSeg.push_back(cand.segments.size());
    m_candNStations.push_back(stations.size());
    m_candBarrel.push_back(cand.barrel);
    m_candSource.push_back(cand.source);
    m_candDuplicateOf.push_back(cand.duplicateOf);
    m_candStartOk.push_back(cand.startParsOk);
    m_candStartQOverP.push_back(cand.startParsOk ? cand.startQOverP : kNaN);
    m_candStartEta.push_back(cand.startParsOk ? cand.startEta : kNaN);
    m_candStartPhi.push_back(cand.startParsOk ? cand.startPhi : kNaN);

    // fit outcome (source 0 only)
    m_fitted += cand.fitted;
    m_candFitted.push_back(cand.fitted);
    float fitQOverP = kNaN;
    float fitEta = kNaN;
    float fitPhi = kNaN;
    float fitChi2 = kNaN;
    if (cand.fitted && tracksMatch && trackIdx < tracks->size()) {
      const auto track = tracks->getTrack(trackIdx);
      fitQOverP = track.qOverP();  // ACTS units: already 1/GeV
      fitEta = Acts::VectorHelpers::eta(track);
      fitPhi = track.phi();
      fitChi2 = track.nDoF() > 0 ? track.chi2() / track.nDoF() : kNaN;
    }
    trackIdx += cand.fitted;
    m_candFitQOverP.push_back(fitQOverP);
    m_candFitEta.push_back(fitEta);
    m_candFitPhi.push_back(fitPhi);
    m_candFitChi2NDoF.push_back(fitChi2);
    m_candHasPred.push_back(cand.hasPrediction);
    m_candPredPtq.push_back(cand.hasPrediction ? cand.predPtq : kNaN);
    m_candPredEta.push_back(cand.hasPrediction ? cand.predEta : kNaN);
    m_candPredPhi.push_back(cand.hasPrediction ? cand.predPhi : kNaN);

    // truth owner: the particle with most segments if it has >= 2
    Particle owner{nullptr};
    unsigned ownerSegs = 0;
    if (m_isMC.value()) {
      std::unordered_map<Particle, unsigned> counts;
      for (const xAOD::MuonSegment* seg : cand.segments) {
        if (Particle part = MuonR4::getTruthMatchedParticle(*seg)) ++counts[part];
      }
      for (const auto& [part, n] : counts) {
        if (n > ownerSegs) {
          ownerSegs = n;
          owner = part;
        }
      }
      if (ownerSegs < 2) {
        owner = nullptr;
        ownerSegs = 0;
      }
    }
    const std::size_t nSeg = cand.segments.size();
    m_candClass.push_back(owner && ownerSegs == nSeg ? 0 : owner ? 1 : 2);
    m_candOwnerSeg.push_back(ownerSegs);
    m_candPurity.push_back(nSeg ? static_cast<float>(ownerSegs) / nSeg : 0.f);
    int16_t tIdx = -1;
    float completeness = 0.f;
    if (owner) {
      const auto& own = particleSegments[owner];
      completeness = own.empty() ? 0.f : static_cast<float>(ownerSegs) / own.size();
      const auto [it, inserted] = truthIndex.emplace(owner, static_cast<int16_t>(truthIndex.size()));
      tIdx = it->second;
      if (inserted) {
        const int q = static_cast<int>(owner->charge());
        const double pMs = momentumAtFirstHit(owner, own);
        m_truthPdgId.push_back(owner->pdgId());
        m_truthPt.push_back(owner->pt() / Gaudi::Units::GeV);
        m_truthEta.push_back(owner->eta());
        m_truthPhi.push_back(owner->phi());
        m_truthQ.push_back(q);
        m_truthPtq.push_back(q * owner->pt() / Gaudi::Units::GeV);
        m_truthPMs.push_back(pMs);
        m_truthQOverPMs.push_back(pMs > 0. ? q / pMs : kNaN);
        m_truthNSeg.push_back(own.size());
      }
    }
    m_candTruthIdx.push_back(tIdx);
    m_candCompleteness.push_back(completeness);

    // truth where the regressed q/p is used: the owner at its earliest sim hit among the
    // candidate's segments (the start parameters of the fit sit at the seed's front segment)
    float msP = kNaN;
    float msQOverP = kNaN;
    float msPtq = kNaN;
    float msEta = kNaN;
    float msPhi = kNaN;
    float msX = kNaN;
    float msY = kNaN;
    float msZ = kNaN;
    const xAOD::MuonSegment* msSegment{nullptr};
    if (owner) {
      const auto [msHit, hitSegment] = firstHit(owner, cand.segments);
      if (msHit) {
        msSegment = hitSegment;
        const HitTruth truth = hitTruth(*gctx, *msHit);
        const int q = static_cast<int>(owner->charge());
        msP = truth.p;
        msQOverP = q / truth.p;
        msPtq = q * truth.p * std::sin(truth.dir.theta());
        msEta = truth.dir.eta();
        msPhi = truth.dir.phi();
        msX = truth.pos.x() / Gaudi::Units::m;
        msY = truth.pos.y() / Gaudi::Units::m;
        msZ = truth.pos.z() / Gaudi::Units::m;
      } else {
        ++m_ownersWithoutHit;
      }
    }
    m_candMsP.push_back(msP);
    m_candMsQOverP.push_back(msQOverP);
    m_candMsPtq.push_back(msPtq);
    m_candMsEta.push_back(msEta);
    m_candMsPhi.push_back(msPhi);
    m_candMsX.push_back(msX);
    m_candMsY.push_back(msY);
    m_candMsZ.push_back(msZ);

    // the candidate graph, exactly as the regressor sees it, plus the classifier edge scores
    batch.clear();
    edgeScores.clear();
    const bool built = index.valid() &&
                       MuonML::TrackGraph::appendCandidate(index, cand.segments, m_opt, batch, &stats, &edgeScores);
    m_candNNodes.push_back(built ? batch.nNodes() : 0);
    m_candNEdges.push_back(built ? batch.nEdges() : 0);
    m_candNMissing.push_back(built ? stats.nMissing : nSeg);
    int16_t msNode = -1;
    if (built && msSegment) {
      const auto it = std::ranges::find(stats.segments, msSegment);
      if (it != stats.segments.end()) msNode = static_cast<int16_t>(it - stats.segments.begin());
    }
    m_candMsNode.push_back(msNode);
    if (!built) continue;
    for (std::size_t n = 0; n < batch.nNodes(); ++n) {
      const xAOD::MuonSegment* seg = stats.segments[n];
      m_nodeCand.push_back(c);
      m_nodeOwner.push_back(owner && MuonR4::getTruthMatchedParticle(*seg) == owner);
      for (std::size_t f = 0; f < MuonML::TrackGraphBatch::kNodeFeatures; ++f) {
        m_nodeFeat[f]->push_back(batch.nodeFeatures[n * MuonML::TrackGraphBatch::kNodeFeatures + f]);
      }
      // label: truth of the segment's own particle
      const NodeTruth truth = nodeTruth(seg);
      m_nodeTruthP.push_back(truth.p);
      m_nodeTruthQOverP.push_back(truth.qOverP);
      m_nodeTruthEta.push_back(truth.eta);
      m_nodeTruthPhi.push_back(truth.phi);
    }
    for (std::size_t e = 0; e < batch.nEdges(); ++e) {
      m_edgeCand.push_back(c);
      m_edgeSrc.push_back(batch.edgeSrc[e]);  // one graph in the batch: indices are local
      m_edgeDst.push_back(batch.edgeDst[e]);
      m_edgeScore.push_back(e < edgeScores.size() ? edgeScores[e] : -1.f);
      for (std::size_t f = 0; f < MuonML::TrackGraphBatch::kEdgeFeatures; ++f) {
        m_edgeFeat[f]->push_back(batch.edgeFeatures[e * MuonML::TrackGraphBatch::kEdgeFeatures + f]);
      }
    }
  }
  if (!m_tree.fill(ctx)) return StatusCode::FAILURE;
  return StatusCode::SUCCESS;
}

StatusCode TrackCandidateDumperAlg::finalize() {
  ATH_MSG_INFO("Dumped " << m_candidates.load() << " track candidates (" << m_fitted.load() << " fitted; "
               << m_stdCandidates.load() << " from the standard seeder, " << m_stdDuplicates.load()
               << " of them with the segments of an ML seed) in " << m_events.load()
               << " events; events whose fitted candidates did not match the tracks: "
               << m_trackMismatchEvents.load() << ", events without a usable segment graph: " << m_noGraph.load()
               << "; truth: owners without a sim hit in their candidate: " << m_ownersWithoutHit.load());
  ATH_CHECK(m_tree.write());
  return StatusCode::SUCCESS;
}

}  // namespace MuonR4
