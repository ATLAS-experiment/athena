/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
// Track regressor part of MlMsTrackSeeder: one graph per seed, cut out of the edge
// classifier's graph by MuonML::TrackGraph (the definition shared with the track-candidate
// dumper), regressed in one ONNX call per event.
#include "MlMsTrackSeeder.h"

#include "Acts/Definitions/Units.hpp"
#include "CxxUtils/phihelper.h"
#include "GaudiKernel/SystemOfUnits.h"
#include "MuonStationIndex/MuonStationIndex.h"
#include "MuonTrackEvent/MsTrackSeed.h"
#include "MuonTruthHelpers/MuonSimHitHelpers.h"
#include "StoreGate/ReadDecorHandle.h"
#include "StoreGate/ReadHandle.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace MuonR4 {

namespace {

/// Mirrors of MlMsTrackSeeder::RegressorCounters (private), checked in regressSeeds()
constexpr std::size_t kNCuts = 16;
constexpr std::size_t kNRegions = 4;
constexpr std::size_t kNGroups = 3;
using Particle = const xAOD::TruthParticle*;
using ParticleCounts = std::unordered_map<Particle, unsigned int>;

ParticleCounts countParticles(std::span<const xAOD::MuonSegment* const> segments) {
  ParticleCounts counts;
  for (const xAOD::MuonSegment* seg : segments) {
    if (Particle part = MuonR4::getTruthMatchedParticle(*seg)) ++counts[part];
  }
  return counts;
}

/// |eta| bin of the truth muon in the diagnostic tables (kRegionNames): barrel, barrel-endcap
/// transition, endcap, forward. Not a detector region: both sides are merged and the
/// transition is split off, which DetectorRegionIndex (EndcapA / Barrel / EndcapC) does not do.
std::size_t absEtaBin(double absEta) {
  return absEta < 1.05 ? 0 : absEta < 1.3 ? 1 : absEta < 2.0 ? 2 : 3;
}
std::size_t relBin(double rel) {
  return rel < 0.05 ? 0 : rel < 0.1 ? 1 : rel < 0.2 ? 2 : rel < 0.5 ? 3 : rel < 1. ? 4 : 5;
}
std::size_t angBin(double d) {
  return d < 0.01 ? 0 : d < 0.02 ? 1 : d < 0.05 ? 2 : d < 0.1 ? 3 : 4;
}
std::size_t predPtBin(double pt) {
  return pt < 3. ? 0 : pt < 5. ? 1 : pt < 10. ? 2 : pt < 20. ? 3 : pt < 50. ? 4 : pt < 100. ? 5 : 6;
}

/// What-if cuts on the RegressorGraph prediction: [kind, threshold]; kind 0: predicted pT below
/// [GeV], 1: |eta(pred) - eta(seed)| above, 2: |dphi(pred, seed)| above. The seed direction is
/// the position of its segment closest to the IP.
constexpr std::array<std::pair<int, double>, kNCuts> kCuts{{
    {0, 2.}, {0, 3.}, {0, 5.}, {0, 7.}, {0, 10.}, {0, 15.},
    {1, 0.05}, {1, 0.1}, {1, 0.2}, {1, 0.3}, {1, 0.5},
    {2, 0.02}, {2, 0.05}, {2, 0.1}, {2, 0.2}, {2, 0.3}}};
constexpr std::array<const char*, kNRegions> kRegionNames{
    "barrel |eta|<1.05", "transition 1.05-1.3", "endcap 1.3-2.0", "endcap 2.0-2.5"};
constexpr std::array<const char*, kNGroups> kGroupNames{"pure", "partial", "junk"};

}  // namespace

double MlMsTrackSeeder::regressedMomentum(const MuonML::TrackGraphPrediction& pred) const {
  return pred.pt() * std::cosh(pred.eta) - m_regMomentumLoss.value();
}

StatusCode MlMsTrackSeeder::regressSeeds(const EventContext& ctx,
                                         const xAOD::MuonSegmentContainer& segments,
                                         std::vector<MsTrackSeed>& outSeeds,
                                         std::size_t begin, bool diag, bool truthDiag,
                                         std::vector<long>& newPos,
                                         std::vector<std::optional<MuonML::TrackGraphPrediction>>* keptPred) const {
  using namespace MuonML;
  using RC = RegressorCounters;
  static_assert(RC::kCuts == kNCuts && RC::kRegions == kNRegions && RC::kGroups == kNGroups);
  const auto start = diag ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
  const std::size_t nSeeds = outSeeds.size() - begin;
  newPos.clear();
  const SegmentEdgeGraphData* graphData{nullptr};
  ATH_CHECK(SG::get(graphData, m_graphKey, ctx));
  // the regressor's node and edge features, read from the classifier graph (the classifier's own
  // edge features if the regressor was trained on them)
  const TrackGraph::GraphIndex index{*graphData, m_regressor->nodeFeatureNames(), m_regressor->edgeFeatureNames()};
  if (!index.valid()) {
    if (m_reg.eventsWithoutGraph++ == 0) {
      ATH_MSG_WARNING("The segment graph '" << m_graphKey.key() << "' does not match the regressor's node or "
                      "edge features (or is inconsistent): no regression. Reported once.");
    }
    return StatusCode::SUCCESS;
  }

  // The debug graph definitions are only evaluated with the truth diagnostics
  const std::size_t nVar = truthDiag ? m_regVariants.size() : 1;
  // segments of every ML component, for the "component" node set
  std::unordered_map<unsigned int, std::vector<const xAOD::MuonSegment*>> componentSegments;
  std::optional<SG::ReadDecorHandle<xAOD::MuonSegmentContainer, std::vector<unsigned int>>> componentAcc{};
  const bool needComponents = m_regUsesComponents &&
      std::any_of(m_regVariants.begin(), m_regVariants.begin() + nVar,
                  [](const auto& opt) { return opt.nodes == TrackGraph::NodeSet::Component; });
  if (needComponents) {
    componentAcc.emplace(m_candidateDecorKey, ctx);
    for (const xAOD::MuonSegment* seg : segments) {
      const std::vector<unsigned int>& payload = (*componentAcc)(*seg);
      if (payload.size() == 2 && payload[0] != 0) componentSegments[payload[0]].push_back(seg);
    }
  }

  TrackGraphBatch batch;
  std::vector<std::vector<long>> graphOf(nVar, std::vector<long>(nSeeds, -1));
  std::vector<std::vector<TrackGraph::CandidateStats>> stats(truthDiag ? nVar : 0,
                                                             std::vector<TrackGraph::CandidateStats>(nSeeds));
  TrackGraph::CandidateStats scratch{};
  for (std::size_t v = 0; v < nVar; ++v) {
    const TrackGraph::Options& opt = m_regVariants[v];
    for (std::size_t s = 0; s < nSeeds; ++s) {
      const MsTrackSeed& seed = outSeeds[begin + s];
      std::span<const xAOD::MuonSegment* const> nodes = seed.segments();
      if (opt.nodes == TrackGraph::NodeSet::Component && !nodes.empty()) {
        const std::vector<unsigned int>& payload = (*componentAcc)(*nodes.front());
        const auto it = payload.size() == 2 ? componentSegments.find(payload[0]) : componentSegments.end();
        if (it != componentSegments.end()) nodes = it->second;
      }
      TrackGraph::CandidateStats* st = truthDiag ? &stats[v][s] : diag ? &scratch : nullptr;
      const auto graphId = static_cast<long>(batch.nGraphs);
      const bool built = TrackGraph::appendCandidate(index, nodes, opt, batch, st);
      if (built) graphOf[v][s] = graphId;
      if (st) {
        m_reg.missing[v] += st->nMissing;
        if (built) {
          ++m_reg.graphs[v];
          m_reg.nodes[v] += st->segments.size();
          m_reg.edges[v] += st->nEdges;
          m_reg.dropped[v] += st->nDroppedIsolated;
        } else if (v == 0) {
          ++m_reg.seedsWithoutGraph;
        }
      }
    }
  }

  std::vector<TrackGraphPrediction> preds;
  const auto onnxStart = diag ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
  ATH_CHECK(m_regressor->predict(ctx, batch, preds));
  if (preds.size() != batch.nGraphs) {
    ATH_MSG_ERROR("Track regressor returned " << preds.size() << " predictions for " << batch.nGraphs << " graphs");
    return StatusCode::FAILURE;
  }
  if (diag && batch.nGraphs) {
    ++m_reg.onnxCalls;
    m_reg.onnxNs += std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - onnxStart).count();
  }

  // Junk-seed cut on the RegressorGraph prediction (same definitions as the what-if table):
  // computed here, applied after the truth tables, which still see every seed
  const bool junkCut = m_regJunkMaxDEta.value() > 0. || m_regJunkMinPt.value() > 0.;
  std::vector<char> vetoed(junkCut ? nSeeds : 0, 0);
  if (junkCut) {
    for (std::size_t s = 0; s < nSeeds; ++s) {
      if (graphOf[0][s] < 0) continue;
      const TrackGraphPrediction& pred = preds[graphOf[0][s]];
      const auto segs = outSeeds[begin + s].segments();
      const xAOD::MuonSegment* inner = *std::ranges::min_element(segs, {}, [](const xAOD::MuonSegment* seg) {
        return seg->position().mag();
      });
      const bool byDEta = m_regJunkMaxDEta.value() > 0. &&
                          std::abs(pred.eta - inner->position().eta()) > m_regJunkMaxDEta.value();
      const bool byPt = m_regJunkMinPt.value() > 0. && pred.pt() < m_regJunkMinPt.value();
      vetoed[s] = byDEta || byPt;
      if (diag) {
        m_reg.vetoDEta += byDEta;
        m_reg.vetoPt += byPt && !byDEta;
      }
    }
  }

  if (truthDiag) {
    // truth owner of every seed: the particle with most segments if it has >= 2
    std::vector<ParticleCounts> seedCounts(nSeeds);
    std::vector<Particle> owner(nSeeds, nullptr);
    std::vector<std::size_t> group(nSeeds, 2);
    for (std::size_t s = 0; s < nSeeds; ++s) {
      const auto segs = outSeeds[begin + s].segments();
      seedCounts[s] = countParticles(segs);
      unsigned int best = 0;
      for (const auto& [part, count] : seedCounts[s]) {
        if (count > best) {
          best = count;
          owner[s] = part;
        }
      }
      if (best < 2) owner[s] = nullptr;
      group[s] = best == segs.size() && best >= 2 ? 0 : best >= 2 ? 1 : 2;
    }

    // residuals and predicted pT, per graph definition
    for (std::size_t v = 0; v < nVar; ++v) {
      for (std::size_t s = 0; s < nSeeds; ++s) {
        if (graphOf[v][s] < 0) continue;
        const TrackGraphPrediction& pred = preds[graphOf[v][s]];
        ++m_reg.predPt[(v * RC::kGroups + group[s]) * RC::kPredPtBins + predPtBin(pred.pt())];
        if (!owner[s]) continue;
        if (std::abs(owner[s]->pdgId()) != 13) {
          if (v == 0) ++m_reg.nonMuonOwner;
          continue;
        }
        const double pt = owner[s]->pt() / Gaudi::Units::GeV;
        const std::size_t idx = (v * RC::kGroups + group[s]) * RC::kRegions + absEtaBin(std::abs(owner[s]->eta()));
        const double rel = std::abs(pred.pt() - pt) / std::max(pt, 1e-3);
        const double dEta = std::abs(pred.eta - owner[s]->eta());
        const double dPhi = std::abs(CxxUtils::deltaPhi<double>(pred.phi, owner[s]->phi()));
        ++m_reg.n[idx];
        m_reg.chargeOk[idx] += pred.charge() == static_cast<int>(owner[s]->charge());
        ++m_reg.relPt[idx * RC::kRelBins + relBin(rel)];
        ++m_reg.dEta[idx * RC::kAngBins + angBin(dEta)];
        ++m_reg.dPhi[idx * RC::kAngBins + angBin(dPhi)];
        m_reg.sumRelPt[idx] += rel;
        m_reg.sumDEta[idx] += dEta;
        m_reg.sumDPhi[idx] += dPhi;
      }
    }

    // selected truth muons (as muon_track_eff.py: pT > RegressorTruthMinPt, |eta| < 2.5) with
    // segments in >= 2 station layers
    std::map<Particle, std::set<Muon::MuonStationIndex::LayerIndex>> muonLayers;
    for (const xAOD::MuonSegment* seg : segments) {
      Particle part = MuonR4::getTruthMatchedParticle(*seg);
      if (!part || std::abs(part->pdgId()) != 13 || part->pt() < m_regTruthMinPt.value() * Gaudi::Units::GeV ||
          std::abs(part->eta()) >= 2.5) {
        continue;
      }
      muonLayers[part].insert(Muon::MuonStationIndex::toLayerIndex(seg->chamberIndex()));
    }
    std::erase_if(muonLayers, [](const auto& entry) { return entry.second.size() < 2; });

    // background segments of the best candidate: most own segments (>= 2), then fewest others
    const auto bkgBin = [](Particle muon, const std::vector<ParticleCounts>& counts,
                           const std::vector<std::size_t>& sizes) -> std::size_t {
      long bestOwn = -1, bestBkg = 0;
      for (std::size_t i = 0; i < counts.size(); ++i) {
        const auto it = counts[i].find(muon);
        if (it == counts[i].end() || it->second < 2) continue;
        const long own = it->second, bkg = static_cast<long>(sizes[i]) - own;
        if (own > bestOwn || (own == bestOwn && bkg < bestBkg)) {
          bestOwn = own;
          bestBkg = bkg;
        }
      }
      return bestOwn < 0 ? 0 : 1 + static_cast<std::size_t>(std::min<long>(bestBkg, 3));
    };
    std::vector<std::size_t> seedSizes(nSeeds);
    for (std::size_t s = 0; s < nSeeds; ++s) seedSizes[s] = outSeeds[begin + s].segments().size();
    std::vector<std::vector<ParticleCounts>> graphCounts(nVar);
    std::vector<std::vector<std::size_t>> graphSizes(nVar);
    for (std::size_t v = 0; v < nVar; ++v) {
      for (std::size_t s = 0; s < nSeeds; ++s) {
        if (graphOf[v][s] < 0) continue;
        graphCounts[v].push_back(countParticles(stats[v][s].segments));
        graphSizes[v].push_back(stats[v][s].segments.size());
      }
    }

    // baseline start parameters of every seed: a seed with valid ones reaches the (costly) fit
    std::vector<std::optional<Acts::BoundTrackParameters>> basePars(nSeeds);
    for (std::size_t s = 0; s < nSeeds; ++s) {
      auto pars = m_seedParameterEstimator->estimateStartParameters(ctx, outSeeds[begin + s]);
      if (pars.ok()) {
        basePars[s] = *pars;
        ++m_reg.fittable[group[s]];
      }
    }

    // what-if cuts on the RegressorGraph prediction
    std::vector<std::array<char, RC::kCuts>> removedBy(nSeeds);
    for (std::size_t s = 0; s < nSeeds; ++s) {
      removedBy[s].fill(0);
      if (graphOf[0][s] < 0) continue;
      const TrackGraphPrediction& pred = preds[graphOf[0][s]];
      const auto segs = outSeeds[begin + s].segments();
      const xAOD::MuonSegment* inner = *std::ranges::min_element(segs, {}, [](const xAOD::MuonSegment* seg) {
        return seg->position().mag();
      });
      const double dEta = std::abs(pred.eta - inner->position().eta());
      const double dPhi = std::abs(CxxUtils::deltaPhi<double>(pred.phi, inner->position().phi()));
      for (std::size_t c = 0; c < RC::kCuts; ++c) {
        const auto [kind, cut] = kCuts[c];
        removedBy[s][c] = kind == 0 ? pred.pt() < cut : kind == 1 ? dEta > cut : dPhi > cut;
        m_reg.removed[c * RC::kGroups + group[s]] += removedBy[s][c];
        m_reg.removedFittable[c * RC::kGroups + group[s]] += removedBy[s][c] && basePars[s].has_value();
      }
    }

    for (const auto& [muon, layers] : muonLayers) {
      const std::size_t r = absEtaBin(std::abs(muon->eta()));
      ++m_reg.muons[r];
      ++m_reg.bestSeedBkg[r * RC::kBkgBins + bkgBin(muon, seedCounts, seedSizes)];
      for (std::size_t v = 0; v < nVar; ++v) {
        ++m_reg.bestGraphBkg[(v * RC::kRegions + r) * RC::kBkgBins + bkgBin(muon, graphCounts[v], graphSizes[v])];
      }
      std::vector<std::size_t> ownedSeeds;
      for (std::size_t s = 0; s < nSeeds; ++s) {
        const auto it = seedCounts[s].find(muon);
        if (it != seedCounts[s].end() && it->second >= 2) ownedSeeds.push_back(s);
      }
      if (ownedSeeds.empty()) continue;
      ++m_reg.muonsSeeded[r];
      if (junkCut) {
        m_reg.vetoMuonsLost[r] += std::ranges::all_of(ownedSeeds, [&](std::size_t s) { return vetoed[s] != 0; });
      }
      for (std::size_t c = 0; c < RC::kCuts; ++c) {
        const bool lost = std::ranges::all_of(ownedSeeds, [&](std::size_t s) { return removedBy[s][c] != 0; });
        m_reg.muonsLost[c * RC::kRegions + r] += lost;
      }
    }

    if (junkCut) {
      for (std::size_t s = 0; s < nSeeds; ++s) m_reg.vetoGroup[group[s]] += vetoed[s];
    }

    // start parameters: baseline vs regressed momentum and charge, owner-muon seeds
    for (std::size_t s = 0; s < nSeeds; ++s) {
      if (graphOf[0][s] < 0 || !owner[s] || std::abs(owner[s]->pdgId()) != 13) continue;
      const std::optional<Acts::BoundTrackParameters>& pars = basePars[s];
      if (!pars) continue;
      const TrackGraphPrediction& pred = preds[graphOf[0][s]];
      const double pTrue = owner[s]->pt() * std::cosh(owner[s]->eta()) / Gaudi::Units::GeV;
      const double pBase = (*pars).absoluteMomentum() / Acts::UnitConstants::GeV;
      const int q = static_cast<int>(owner[s]->charge());
      const std::size_t r = absEtaBin(std::abs(owner[s]->eta()));
      ++m_reg.spN[r];
      m_reg.spChargeBase[r] += ((*pars).charge() < 0. ? -1 : 1) == q;
      m_reg.spChargeReg[r] += pred.charge() == q;
      ++m_reg.spRelPBase[r * RC::kRelBins + relBin(std::abs(pBase - pTrue) / pTrue)];
      ++m_reg.spRelPReg[r * RC::kRelBins + relBin(std::abs(regressedMomentum(pred) - pTrue) / pTrue)];
    }
  }

  // Apply the junk-seed cut: erase the vetoed seeds, keeping the order of the others
  std::size_t nKept = nSeeds;
  std::vector<long> predOf(nSeeds);
  for (std::size_t s = 0; s < nSeeds; ++s) predOf[s] = graphOf[0][s];
  if (junkCut && std::ranges::any_of(vetoed, [](char v) { return v != 0; })) {
    newPos.assign(nSeeds, -1);
    std::size_t out = 0;
    for (std::size_t s = 0; s < nSeeds; ++s) {
      if (vetoed[s]) continue;
      newPos[s] = static_cast<long>(out);
      predOf[out] = predOf[s];
      if (out != s) outSeeds[begin + out] = std::move(outSeeds[begin + s]);
      ++out;
    }
    outSeeds.erase(outSeeds.begin() + static_cast<std::ptrdiff_t>(begin + out), outSeeds.end());
    nKept = out;
    predOf.resize(nKept);
  }

  if (keptPred) {
    keptPred->assign(nKept, std::nullopt);
    for (std::size_t s = 0; s < nKept; ++s) {
      if (predOf[s] >= 0) (*keptPred)[s] = preds[predOf[s]];
    }
  }

  // RegressorStartParameters: keep the predictions of the seeds handed to MsTrackFindingAlg. They
  // are found again by address (the alg fits the seeds in place, in this order); the first segment
  // and the size of every seed are kept to check the match.
  if (m_regStartPars.value()) {
    RegressorSlot slot{};
    slot.event = ctx.evt();
    slot.predPtrs.resize(nKept, nullptr);
    slot.pred.resize(nKept);
    slot.valid.assign(nKept, 0);
    slot.firstSeg.resize(nKept, nullptr);
    slot.nSeg.resize(nKept, 0);
    for (std::size_t s = 0; s < nKept; ++s) {
      slot.predPtrs[s] = &outSeeds[begin + s];
      const auto segs = outSeeds[begin + s].segments();
      slot.firstSeg[s] = segs.empty() ? nullptr : segs.front();
      slot.nSeg[s] = segs.size();
      if (predOf[s] < 0) continue;
      slot.pred[s] = preds[predOf[s]];
      slot.valid[s] = 1;
    }
    std::lock_guard lock{m_regMutex};
    m_regSlots[ctx.slot()] = std::move(slot);
  }

  if (diag) {
    ++m_reg.events;
    m_reg.seeds += nSeeds;
    m_reg.totalNs += std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - start).count();
  }
  return StatusCode::SUCCESS;
}

Acts::Result<Acts::BoundTrackParameters> MlMsTrackSeeder::applyRegressedMomentum(
    const EventContext& ctx, const MsTrackSeed& seed,
    //coverity[PASS_BY_VALUE]
    Acts::Result<Acts::BoundTrackParameters> pars) const {
  if (!pars.ok()) return pars;
  const bool diag = msgLvl(MSG::DEBUG);
  enum Outcome : std::size_t { OutOfScope = 0, NoPrediction, LookupMismatch, Unphysical, ChargeDisagrees, Replaced };
  if (!inStartScope(seed)) {
    if (diag) ++m_reg.apply[OutOfScope];
    return pars;
  }
  std::optional<MuonML::TrackGraphPrediction> pred{};
  bool mismatch{false};
  {
    std::lock_guard lock{m_regMutex};
    const auto it = m_regSlots.find(ctx.slot());
    if (it != m_regSlots.end() && it->second.event == ctx.evt()) {
      const RegressorSlot& slot = it->second;
      const auto found = std::find_if(slot.predPtrs.begin(), slot.predPtrs.end(),
                                      [&](const MsTrackSeed* p) { return p == &seed; });
      if (found != slot.predPtrs.end()) {
        const auto i = static_cast<std::size_t>(std::distance(slot.predPtrs.begin(), found));
        // Safety check: the seed asked for must be the one regressed at this position
        const auto segs = seed.segments();
        mismatch = segs.size() != slot.nSeg[i] ||
                   (segs.empty() ? nullptr : segs.front()) != slot.firstSeg[i];
        if (!mismatch && slot.valid[i]) pred = slot.pred[i];
      }
    }
  }
  if (mismatch) {
    if (!m_regLookupWarned.exchange(true)) {
      ATH_MSG_WARNING("RegressorStartParameters: a seed asked for start parameters is not the seed regressed "
                      "at its position (were the seeds reordered after seeding?); the baseline q/p is kept "
                      "for such seeds. Reported once.");
    }
    if (diag) ++m_reg.apply[LookupMismatch];
    return pars;
  }
  if (!pred) {
    if (diag) ++m_reg.apply[NoPrediction];
    return pars;
  }
  const double p = regressedMomentum(*pred);
  if (!(p >= 1.)) {  // keep the baseline for unphysical regressed momenta
    if (diag) ++m_reg.apply[Unphysical];
    return pars;
  }
  const Acts::BoundTrackParameters& baseline = *pars;
  Acts::BoundVector values = baseline.parameters();
  const double baseCharge = values[Acts::eBoundQOverP] < 0. ? -1. : 1.;
  if (m_regMode == StartMode::Agree && pred->charge() != baseCharge) {
    if (diag) ++m_reg.apply[ChargeDisagrees];
    return pars;
  }
  const double charge = m_regMode == StartMode::Magnitude ? baseCharge : pred->charge();
  const double qOverP = charge / (p * Acts::UnitConstants::GeV);
  if (diag) {
    ++m_reg.apply[Replaced];
    const double baseQOverP = values[Acts::eBoundQOverP];
    m_reg.applyChargeFlip += (baseQOverP * qOverP < 0.);
    m_reg.applyBigChange += (baseQOverP != 0. && std::abs(std::abs(baseQOverP / qOverP) - 1.) > 0.5);
  }
  values[Acts::eBoundQOverP] = qOverP;
  std::optional<Acts::BoundMatrix> cov = baseline.covariance();
  if (cov) (*cov)(Acts::eBoundQOverP, Acts::eBoundQOverP) = std::pow(m_regMomentumRes.value() * qOverP, 2);
  return Acts::BoundTrackParameters{baseline.referenceSurface().getSharedPtr(), values, cov,
                                    baseline.particleHypothesis()};
}

bool MlMsTrackSeeder::inStartScope(const MsTrackSeed& seed) const {
  using Muon::MuonStationIndex::StIndex;
  switch (m_regScope) {
    case StartScope::All: return true;
    case StartScope::Barrel: return seed.location() == MsTrackSeed::Location::Barrel;
    case StartScope::Endcap: return seed.location() != MsTrackSeed::Location::Barrel;
    case StartScope::NoInner:
      // NSW segments carry the EI chamber indices
      return std::ranges::none_of(seed.segments(), [](const xAOD::MuonSegment* seg) {
        const StIndex st = Muon::MuonStationIndex::toStationIndex(seg->chamberIndex());
        return st == StIndex::BI || st == StIndex::EI;
      });
  }
  return true;
}

void MlMsTrackSeeder::printRegressorSummary() const {
  using RC = RegressorCounters;
  if (m_reg.events == 0) return;
  const double nEvents = m_reg.events.load();
  ATH_MSG_DEBUG("TrackGraphRegressor summary (" << m_reg.events.load() << " events): seeds=" << m_reg.seeds.load()
                << ", seeds without a graph (no segment in the classifier graph)=" << m_reg.seedsWithoutGraph.load()
                << ", events without a usable graph=" << m_reg.eventsWithoutGraph.load()
                << ", ONNX calls=" << m_reg.onnxCalls.load()
                << ", time " << m_reg.totalNs.load() * 1e-6 / nEvents << " ms/event (ONNX "
                << m_reg.onnxNs.load() * 1e-6 / nEvents << " ms/event; with the truth diagnostics all "
                << (m_truthDiag.value() ? m_regVariants.size() : 1) << " graph definitions and the truth tables are included)"
                << ", RegressorStartParameters=" << m_regStartPars.value()
                << " (RegressorMomentumLoss=" << m_regMomentumLoss.value() << " GeV, scope "
                << m_regStartScope.value() << ", mode " << m_regStartModeName.value() << ")");
  if (m_regStartPars.value()) {
    using RC = RegressorCounters;
    std::size_t asked = 0;
    for (std::size_t i = 0; i < RC::kApply; ++i) asked += m_reg.apply[i].load();
    ATH_MSG_DEBUG("  start parameters with valid baseline=" << asked << ": out of scope=" << m_reg.apply[0].load()
                  << ", no prediction=" << m_reg.apply[1].load() << ", lookup mismatch (baseline kept)="
                  << m_reg.apply[2].load() << ", regressed p < 1 GeV=" << m_reg.apply[3].load()
                  << ", charge disagrees (agree mode, baseline kept)=" << m_reg.apply[4].load()
                  << ", q/p replaced=" << m_reg.apply[5].load() << " (charge flipped vs baseline="
                  << m_reg.applyChargeFlip.load() << ", |p_reg/p_base - 1| > 0.5=" << m_reg.applyBigChange.load() << ")");
  }
  if (m_regJunkMaxDEta.value() > 0. || m_regJunkMinPt.value() > 0.) {
    using RC = RegressorCounters;
    std::ostringstream lost;
    for (std::size_t r = 0; r < RC::kRegions; ++r) lost << (r ? "/" : "") << m_reg.vetoMuonsLost[r].load();
    ATH_MSG_DEBUG("  junk-seed cut (|deta| > " << m_regJunkMaxDEta.value() << ", pT < " << m_regJunkMinPt.value()
                  << " GeV): seeds erased by deta=" << m_reg.vetoDEta.load() << ", by pT only=" << m_reg.vetoPt.load()
                  << "; with the truth diagnostics: erased pure/partial/junk=" << m_reg.vetoGroup[0].load() << "/"
                  << m_reg.vetoGroup[1].load() << "/" << m_reg.vetoGroup[2].load()
                  << ", selected muons left without a seed (barrel/transition/endcap<2/endcap>=2)=" << lost.str());
  }
  const std::size_t nVar = m_truthDiag.value() ? m_regVariants.size() : 1;
  for (std::size_t v = 0; v < nVar; ++v) {
    const double graphs = std::max<double>(1., m_reg.graphs[v].load());
    ATH_MSG_DEBUG("  graph " << v << " " << MuonML::TrackGraph::toString(m_regVariants[v])
                  << (v == 0 ? " (RegressorGraph)" : "") << ": graphs=" << m_reg.graphs[v].load()
                  << ", nodes/graph=" << m_reg.nodes[v].load() / graphs
                  << ", directed edges/graph=" << m_reg.edges[v].load() / graphs
                  << ", segments not in the classifier graph=" << m_reg.missing[v].load()
                  << ", isolated nodes dropped=" << m_reg.dropped[v].load());
  }
  if (!m_truthDiag.value()) return;

  const auto bins = [](const auto& counters, std::size_t offset, std::size_t n) {
    std::stringstream sstr;
    for (std::size_t b = 0; b < n; ++b) sstr << (b ? "/" : "") << counters[offset + b].load();
    return sstr.str();
  };
  ATH_MSG_DEBUG("Regressor residuals vs the seed's truth muon (production vertex): n, charge ok [%], mean |dpT/pT| "
                "and bins <0.05/0.1/0.2/0.5/1/>=1, mean |deta| and bins <0.01/0.02/0.05/0.1/>=0.1, mean |dphi| "
                "(same bins); non-muon owners (skipped)=" << m_reg.nonMuonOwner.load());
  for (std::size_t v = 0; v < nVar; ++v) {
    for (std::size_t g = 0; g < 2; ++g) {
      for (std::size_t r = 0; r < RC::kRegions; ++r) {
        const std::size_t idx = (v * RC::kGroups + g) * RC::kRegions + r;
        const std::size_t n = m_reg.n[idx].load();
        if (n == 0) continue;
        ATH_MSG_DEBUG("  graph " << v << " " << kGroupNames[g] << " " << kRegionNames[r] << ": n=" << n
                      << ", charge ok=" << 100. * m_reg.chargeOk[idx].load() / n
                      << ", |dpT/pT| mean=" << m_reg.sumRelPt[idx].load() / n << " bins=" << bins(m_reg.relPt, idx * RC::kRelBins, RC::kRelBins)
                      << ", |deta| mean=" << m_reg.sumDEta[idx].load() / n << " bins=" << bins(m_reg.dEta, idx * RC::kAngBins, RC::kAngBins)
                      << ", |dphi| mean=" << m_reg.sumDPhi[idx].load() / n << " bins=" << bins(m_reg.dPhi, idx * RC::kAngBins, RC::kAngBins));
      }
    }
  }
  ATH_MSG_DEBUG("Predicted pT of the seeds <3/3-5/5-10/10-20/20-50/50-100/>=100 GeV:");
  for (std::size_t v = 0; v < nVar; ++v) {
    std::stringstream sstr;
    for (std::size_t g = 0; g < RC::kGroups; ++g) {
      sstr << (g ? " | " : "") << kGroupNames[g] << " "
           << bins(m_reg.predPt, (v * RC::kGroups + g) * RC::kPredPtBins, RC::kPredPtBins);
    }
    ATH_MSG_DEBUG("  graph " << v << ": " << sstr.str());
  }
  ATH_MSG_DEBUG("Truth muons (pT>" << m_regTruthMinPt.value() << " GeV, |eta|<2.5, segments in >=2 layers): "
                "background segments of the best candidate holding >=2 of their segments, "
                "no candidate/0/1/2/>=3");
  for (std::size_t r = 0; r < RC::kRegions; ++r) {
    std::stringstream sstr;
    for (std::size_t v = 0; v < nVar; ++v) {
      sstr << ", graph " << v << " " << bins(m_reg.bestGraphBkg, (v * RC::kRegions + r) * RC::kBkgBins, RC::kBkgBins);
    }
    ATH_MSG_DEBUG("  " << kRegionNames[r] << ": muons=" << m_reg.muons[r].load()
                  << ", best seed " << bins(m_reg.bestSeedBkg, r * RC::kBkgBins, RC::kBkgBins) << sstr.str());
  }
  {
    std::stringstream seeded;
    for (std::size_t r = 0; r < RC::kRegions; ++r) seeded << (r ? "/" : "") << m_reg.muonsSeeded[r].load();
    ATH_MSG_DEBUG("What-if cuts on the RegressorGraph prediction (seeds are NOT removed): seeds removed "
                  "pure/partial/junk, seeded truth muons left without a seed holding >=2 of their segments per "
                  "region (seeded muons " << seeded.str() << "); seed direction = position of its segment closest to the IP");
  }
  // mean fit time of the junk seeds with valid start parameters (D1 timing, junkNoTruth + junkMixed)
  double junkFitMs = 0.;
  {
    std::uint64_t ns = 0;
    std::size_t n = 0;
    for (const std::size_t cls : {2ul, 3ul}) {
      ns += m_anatomy.fitNs[cls * 2 + 1].load();
      n += m_anatomy.fitCount[cls * 2 + 1].load();
    }
    if (n) junkFitMs = ns * 1e-6 / n;
  }
  ATH_MSG_DEBUG("  seeds with valid baseline start parameters (they reach the fit; with FallbackOverlapMarkers a "
                "linked variant is still skipped if its main seed fits) pure/partial/junk="
                << bins(m_reg.fittable, 0, RC::kGroups) << "; mean junk fit time " << junkFitMs << " ms/fit");
  constexpr std::array<const char*, 3> kCutNames{"pT(pred) < ", "|eta(pred)-eta(seed)| > ", "|dphi(pred,seed)| > "};
  for (std::size_t c = 0; c < RC::kCuts; ++c) {
    const double savedMs = m_reg.removedFittable[c * RC::kGroups + 2].load() * junkFitMs / nEvents;
    ATH_MSG_DEBUG("  " << kCutNames[kCuts[c].first] << kCuts[c].second << ": removed "
                  << bins(m_reg.removed, c * RC::kGroups, RC::kGroups) << " (with valid start parameters "
                  << bins(m_reg.removedFittable, c * RC::kGroups, RC::kGroups) << ", junk fit time saved ~"
                  << savedMs << " ms/event), muons lost " << bins(m_reg.muonsLost, c * RC::kRegions, RC::kRegions));
  }
  ATH_MSG_DEBUG("Start parameters of owner-muon seeds with valid baseline start parameters (RegressorGraph, "
                "regressed p = pT cosh(eta) - RegressorMomentumLoss) vs the truth vertex momentum: charge ok "
                "baseline/regressor, |dp/p| bins <0.05/0.1/0.2/0.5/1/>=1");
  for (std::size_t r = 0; r < RC::kRegions; ++r) {
    const std::size_t n = m_reg.spN[r].load();
    if (n == 0) continue;
    ATH_MSG_DEBUG("  " << kRegionNames[r] << ": n=" << n << ", charge ok " << 100. * m_reg.spChargeBase[r].load() / n
                  << "% / " << 100. * m_reg.spChargeReg[r].load() / n << "%, |dp/p| baseline "
                  << bins(m_reg.spRelPBase, r * RC::kRelBins, RC::kRelBins) << ", regressor "
                  << bins(m_reg.spRelPReg, r * RC::kRelBins, RC::kRelBins));
  }
}

}  // namespace MuonR4
