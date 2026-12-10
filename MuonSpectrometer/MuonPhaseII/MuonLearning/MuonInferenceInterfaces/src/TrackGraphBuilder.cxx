/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonInferenceInterfaces/TrackGraphBuilder.h"

#include "MuonStationIndex/MuonStationIndex.h"

#include <algorithm>
#include <sstream>

namespace MuonML::TrackGraph {

  std::string toString(const Options& opt) {
    std::ostringstream sstr;
    sstr << (opt.nodes == NodeSet::Seed ? "seed" : "component") << "/"
         << (opt.edges == EdgeMode::Classifier ? "classifier" : "all") << "/"
         << opt.minEdgeScore << "/" << (opt.dropIsolated ? 1 : 0);
    return sstr.str();
  }

  /// Parses the toString() format; std::nullopt if malformed.
  std::optional<Options> parseOptions(std::string_view spec) {
    std::array<std::string_view, 4> tokens{};
    std::size_t n = 0;
    while (n < tokens.size()) {
      const std::size_t slash = spec.find('/');
      tokens[n++] = spec.substr(0, slash);
      if (slash == std::string_view::npos) break;
      spec.remove_prefix(slash + 1);
    }
    if (n != 4 || spec.find('/') != std::string_view::npos) return std::nullopt;
    Options opt{};
    if (tokens[0] == "seed") opt.nodes = NodeSet::Seed;
    else if (tokens[0] == "component") opt.nodes = NodeSet::Component;
    else return std::nullopt;
    if (tokens[1] == "classifier") opt.edges = EdgeMode::Classifier;
    else if (tokens[1] == "all") opt.edges = EdgeMode::AllPairs;
    else return std::nullopt;
    try {
      opt.minEdgeScore = std::stof(std::string{tokens[2]});
    } catch (...) {
      return std::nullopt;
    }
    if (tokens[3] == "0") opt.dropIsolated = false;
    else if (tokens[3] == "1") opt.dropIsolated = true;
    else return std::nullopt;
    return opt;
  }

  GraphIndex::GraphIndex(const SegmentEdgeGraphData& data, const std::vector<std::string>& targetFeatureNames,
                         const std::vector<std::string>& edgeFeatureNames)
      : m_data{data} {
    const SegmentEdgeGraph& graph = data.graph;
    m_nodeOf.reserve(graph.nNodes);
    for (std::size_t node = 0; node < graph.nNodes; ++node) m_nodeOf.emplace(graph.segments[node], node);
    m_outEdges.assign(graph.nNodes, {});
    for (std::size_t edge = 0; edge < graph.nEdges; ++edge) {
      const auto src = static_cast<std::size_t>(graph.edgeIndex[2 * edge]);
      if (src < graph.nNodes) m_outEdges[src].push_back(edge);
    }
    // edge feature buffer providing the consumer's set
    bool edgeSetFound = true;
    if (edgeFeatureNames.empty() || edgeFeatureNames == v1EdgeFeatureNames()) {
      m_edgeFeatures = &graph.edgeFeatures;
    } else if (edgeFeatureNames == data.edgeFeatureNames) {
      m_v1Edges = graph.modelEdgeFeatures.empty();  // a v1-feature model has no own buffer
      m_edgeFeatures = m_v1Edges ? &graph.edgeFeatures : &graph.modelEdgeFeatures;
    } else {
      edgeSetFound = false;
      m_edgeFeatures = &graph.edgeFeatures;
    }
    const std::size_t nFeat = TrackGraphBatch::kNodeFeatures;
    m_valid = edgeSetFound && graph.nodeFeatures.size() == graph.nNodes * nFeat &&
              m_edgeFeatures->size() == graph.nEdges * TrackGraphBatch::kEdgeFeatures &&
              data.edgeProbability.size() == graph.nEdges;
    // source column of every named feature
    const auto column = [&](std::string_view name) -> std::optional<std::size_t> {
      const auto it = std::ranges::find(data.nodeFeatureNames, name);
      if (it == data.nodeFeatureNames.end()) return std::nullopt;
      return static_cast<std::size_t>(it - data.nodeFeatureNames.begin());
    };
    constexpr std::array<std::string_view, 8> kGeometry{
        "segmentPositionX_m", "segmentPositionY_m", "segmentPositionZ_m",
        "segmentDirectionX", "segmentDirectionY", "segmentDirectionZ",
        "bucket_chamberIndex", "bucket_sector"};
    for (std::size_t i = 0; i < kGeometry.size(); ++i) {
      const auto col = column(kGeometry[i]);
      m_valid = m_valid && col.has_value();
      m_geometryColumn[i] = col.value_or(0);
    }
    m_order.resize(nFeat);
    if (targetFeatureNames.empty()) {
      for (std::size_t i = 0; i < nFeat; ++i) m_order[i] = i;
    } else {
      m_valid = m_valid && targetFeatureNames.size() == nFeat;
      for (std::size_t i = 0; i < nFeat && i < targetFeatureNames.size(); ++i) {
        const auto col = column(targetFeatureNames[i]);
        m_valid = m_valid && col.has_value();
        m_order[i] = col.value_or(i);
      }
    }
  }

  bool appendCandidate(const GraphIndex& index,
                       std::span<const xAOD::MuonSegment* const> segments,
                       const Options& opt, TrackGraphBatch& batch,
                       CandidateStats* stats,
                       std::vector<float>* edgeScores) {
    if (stats) *stats = CandidateStats{};
    if (!index.valid()) return false;
    // all-pairs edge features are recomputed here, in the v1 layout only
    if (opt.edges == EdgeMode::AllPairs && !index.usesV1EdgeFeatures()) return false;
    // candidate nodes, without duplicates, in the order given
    std::vector<std::size_t> nodes;
    nodes.reserve(segments.size());
    std::size_t missing = 0;
    for (const xAOD::MuonSegment* segment : segments) {
      const auto node = index.node(segment);
      if (!node) {
        ++missing;
        continue;
      }
      if (!std::ranges::contains(nodes, *node)) nodes.push_back(*node);
    }
    if (nodes.empty()) {
      if (stats) stats->nMissing = missing;
      return false;
    }
    std::unordered_map<std::size_t, std::size_t> local;
    local.reserve(nodes.size());
    for (std::size_t i = 0; i < nodes.size(); ++i) local.emplace(nodes[i], i);

    // directed edges in local node indices, with their features
    using Features_t = std::array<float, TrackGraphBatch::kEdgeFeatures>;
    struct LocalEdge {
      std::size_t src{};
      std::size_t dst{};
      Features_t features{};
      float score{-1.f};  //!< classifier probability, -1 = not a classifier edge
    };
    std::vector<LocalEdge> edges;
    const SegmentEdgeGraphData& data = index.data();
    if (opt.edges == EdgeMode::Classifier) {
      for (std::size_t i = 0; i < nodes.size(); ++i) {
        for (const std::size_t edge : index.outEdges(nodes[i])) {
          const auto dstIt = local.find(static_cast<std::size_t>(data.graph.edgeIndex[2 * edge + 1]));
          if (dstIt == local.end()) continue;
          if (data.edgeProbability[edge] < opt.minEdgeScore) continue;
          LocalEdge e{i, dstIt->second, {}, data.edgeProbability[edge]};
          // the consumer's edge feature set (v1, or the classifier's own: not recomputed)
          std::copy_n(index.edgeFeatures().begin() + edge * TrackGraphBatch::kEdgeFeatures,
                      TrackGraphBatch::kEdgeFeatures, e.features.begin());
          edges.push_back(e);
        }
      }
    } else {
      // Same definitions as SegmentEdgeClassifierTool::buildGraph (appendDirectedPair): the cuts
      // are symmetric, so each pair is tested once and gives both directed edges
      constexpr int nSectors = static_cast<int>(Muon::MuonStationIndex::numberOfSectors());
      const auto sectorDistance = [](int a, int b) {
        const int d = std::abs(a - b);
        return std::min(d, nSectors - d);
      };
      const auto g = [&](std::size_t node, std::size_t k) { return index.geometry(node, k); };
      // the classifier's score of the directed edge src -> dst, -1 if it is not a candidate edge
      const auto classifierScore = [&](std::size_t src, std::size_t dst) {
        if (!edgeScores) return -1.f;
        for (const std::size_t edge : index.outEdges(src)) {
          if (static_cast<std::size_t>(data.graph.edgeIndex[2 * edge + 1]) == dst) {
            return data.edgeProbability[edge];
          }
        }
        return -1.f;
      };
      
      for (std::size_t i = 0; i < nodes.size(); ++i) {
        for (std::size_t j = i + 1; j < nodes.size(); ++j) {
          const std::size_t a = nodes[i];
          const std::size_t b = nodes[j];
          const float cosAngle = g(a, 3) * g(b, 3) + g(a, 4) * g(b, 4) + g(a, 5) * g(b, 5);
          if (cosAngle < opt.cosMin) continue;
          const int secA = static_cast<int>(std::lround(g(a, 7)));
          const int secB = static_cast<int>(std::lround(g(b, 7)));
          if (sectorDistance(secA, secB) > opt.maxDeltaSector) continue;
          const float dx = g(b, 0) - g(a, 0);
          const float dy = g(b, 1) - g(a, 1);
          const float dz = g(b, 2) - g(a, 2);
          const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
          const float sameChamber = float(g(a, 6) == g(b, 6));
          const float sameSector = float(secA == secB);
          // a -> b, and b -> a with the antisymmetric displacement flipped
          edges.emplace_back(i, j, Features_t{dx, dy, dz, dist, cosAngle, sameChamber, sameSector},
                                    classifierScore(a, b));
          edges.emplace_back(j, i, Features_t{-dx, -dy, -dz, dist, cosAngle, sameChamber, sameSector},
                                    classifierScore(b, a));
        }
      }
    }

    // optional removal of the nodes without any kept edge
    std::vector<std::size_t> newIndex(nodes.size());
    std::size_t nKept = nodes.size();
    std::size_t dropped = 0;
    if (opt.dropIsolated && !edges.empty()) {
      std::vector<char> connected(nodes.size(), 0);
      for (const LocalEdge& e : edges) connected[e.src] = connected[e.dst] = 1;
      nKept = 0;
      for (std::size_t i = 0; i < nodes.size(); ++i) {
        newIndex[i] = connected[i] ? nKept++ : nodes.size();
      }
      dropped = nodes.size() - nKept;
    } else {
      for (std::size_t i = 0; i < nodes.size(); ++i) newIndex[i] = i;
    }

    const auto graphId = static_cast<std::int64_t>(batch.nGraphs);
    const auto offset = static_cast<std::int64_t>(batch.nNodes());
    if (stats) stats->segments.reserve(nKept);
    for (std::size_t i = 0; i < nodes.size(); ++i) {
      if (newIndex[i] == nodes.size()) continue;
      for (std::size_t f = 0; f < TrackGraphBatch::kNodeFeatures; ++f) {
        batch.nodeFeatures.push_back(index.feature(nodes[i], f));
      }
      batch.nodeGraph.push_back(graphId);
      if (stats) stats->segments.push_back(data.graph.segments[nodes[i]]);
    }
    for (const LocalEdge& e : edges) {
      batch.edgeSrc.push_back(offset + static_cast<std::int64_t>(newIndex[e.src]));
      batch.edgeDst.push_back(offset + static_cast<std::int64_t>(newIndex[e.dst]));
      batch.edgeFeatures.insert(batch.edgeFeatures.end(), e.features.begin(), e.features.end());
      if (edgeScores) edgeScores->push_back(e.score);
    }
    ++batch.nGraphs;
    if (stats) {
      stats->nEdges = edges.size();
      stats->nMissing = missing;
      stats->nDroppedIsolated = dropped;
    }
    return true;
  }

}  // namespace MuonML::TrackGraph
