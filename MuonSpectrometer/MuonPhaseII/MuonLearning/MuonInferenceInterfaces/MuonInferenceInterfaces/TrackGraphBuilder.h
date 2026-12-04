/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONINFERENCEINTERFACES_TRACKGRAPHBUILDER_H
#define MUONINFERENCEINTERFACES_TRACKGRAPHBUILDER_H

#include "GaudiKernel/SystemOfUnits.h"
#include "MuonInferenceInterfaces/ITrackGraphRegressorTool.h"
#include "MuonInferenceInterfaces/SegmentEdgeGraphData.h"
#include "xAODMuon/MuonSegment.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

/**
 * Track-candidate graphs cut out of the edge classifier's segment graph
 * (SegmentEdgeGraphData). The one definition used by every consumer: the track regressor
 * inference in MlMsTrackSeeder and the track-candidate dumper that writes training graphs,
 * so that training and inference graphs are built identically.
 *
 * A candidate is a list of segments (e.g. the segments of one MsTrackSeed). Its graph takes
 * the classifier's node features of those segments and either the classifier's candidate
 * edges among them (optionally above an edge-score cut) or all segment pairs, with the edge
 * features recomputed from the node features exactly as SegmentEdgeClassifierTool does.
 *
 * Edge features of classifier edges: the consumer names the set it was trained on (GraphIndex).
 * The v1 set reads SegmentEdgeGraph::edgeFeatures; the edge classifier's own set (e.g. v2)
 * reads the features the classifier model consumed, so the graph is the classifier's graph
 * (nodes, edges and features) and nothing is recomputed. All-pairs edges need the v1 set.
 */
namespace MuonML::TrackGraph {

  /// Which segments form the candidate graph
  enum class NodeSet : std::uint8_t {
    Seed = 0,       //!< the seed's own segments
    Component = 1   //!< every segment of the seed's ML component (the regressor's training domain)
  };
  /// Which edges connect them
  enum class EdgeMode : std::uint8_t {
    Classifier = 0,  //!< candidate edges scored by the edge classifier (pre-ONNX caps apply)
    AllPairs = 1     //!< every pair inside the sector and opening-angle windows
  };

  struct Options {
    NodeSet nodes{NodeSet::Seed};
    EdgeMode edges{EdgeMode::Classifier};
    float minEdgeScore{0.f};   //!< Classifier: keep edges with probability >= this
    bool dropIsolated{false};  //!< drop nodes without a kept edge (all kept if no node has one)
    /// AllPairs: opening-angle window, the classifier's MaxDeltaThetaDeg
    float cosMin{static_cast<float>(std::cos(35. * Gaudi::Units::deg))};
    int maxDeltaSector{1};     //!< AllPairs: sector window (wrapping around the 16 sectors)
  };

  /// "seed|component/classifier|all/<minEdgeScore>/<dropIsolated 0|1>"
  std::string toString(const Options& opt);

  /// Parses the toString() format; std::nullopt if malformed.
  std::optional<Options> parseOptions(std::string_view spec);

  /// Per-event lookup tables of a SegmentEdgeGraphData.
  class GraphIndex {
  public:
    /// @param targetFeatureNames node feature order of the consumer (e.g. the regressor model);
    ///        empty = keep the graph's order
    /// @param edgeFeatureNames edge features of the consumer: empty or the v1 set read
    ///        SegmentEdgeGraph::edgeFeatures; the edge classifier's own set
    ///        (SegmentEdgeGraphData::edgeFeatureNames) reads the features the classifier model
    ///        consumed. Any other set: not valid.
    GraphIndex(const SegmentEdgeGraphData& data, const std::vector<std::string>& targetFeatureNames,
               const std::vector<std::string>& edgeFeatureNames = {});

    /// False if the feature layouts do not match: no candidate graph can be built
    bool valid() const { return m_valid; }
    const SegmentEdgeGraphData& data() const { return m_data; }
    std::optional<std::size_t> node(const xAOD::MuonSegment* segment) const {
      const auto it = m_nodeOf.find(segment);
      if (it == m_nodeOf.end()) return std::nullopt;
      return it->second;
    }
    std::span<const std::size_t> outEdges(std::size_t node) const { return m_outEdges[node]; }
    /// Node feature `i` of the consumer's order
    float feature(std::size_t node, std::size_t i) const {
      return m_data.graph.nodeFeatures[node * TrackGraphBatch::kNodeFeatures + m_order[i]];
    }
    /// pos x/y/z [m], dir x/y/z, chamberIndex, sector of a node
    float geometry(std::size_t node, std::size_t i) const {
      return m_data.graph.nodeFeatures[node * TrackGraphBatch::kNodeFeatures + m_geometryColumn[i]];
    }
    /// Edge features of the consumer's set, packed [E, kEdgeFeatures] in classifier edge order
    const std::vector<float>& edgeFeatures() const { return *m_edgeFeatures; }
    /// True if the consumer's edge features are the v1 set (all-pairs edges need it)
    bool usesV1EdgeFeatures() const { return m_v1Edges; }

  private:
    const SegmentEdgeGraphData& m_data;
    std::unordered_map<const xAOD::MuonSegment*, std::size_t> m_nodeOf{};
    std::vector<std::vector<std::size_t>> m_outEdges{};
    std::vector<std::size_t> m_order{};
    std::array<std::size_t, 8> m_geometryColumn{};
    const std::vector<float>* m_edgeFeatures{nullptr};
    bool m_v1Edges{true};
    bool m_valid{false};
  };

  /// What went into one candidate graph
  struct CandidateStats {
    std::vector<const xAOD::MuonSegment*> segments{};  //!< graph nodes, in batch order
    std::size_t nEdges{0};            //!< directed edges
    std::size_t nMissing{0};          //!< requested segments that are not classifier graph nodes
    std::size_t nDroppedIsolated{0};  //!< nodes removed by dropIsolated
  };

  /// Appends the graph of the candidate made of @p segments to @p batch as graph batch.nGraphs.
  /// Returns false, leaving the batch unchanged, if none of the segments is a graph node, the
  /// index is not valid, or all-pairs edges are asked with non-v1 edge features.
  /// @param edgeScores if given, the edge classifier's (symmetrised) probability of every appended
  ///        edge is pushed back, in batch edge order; -1 for an AllPairs edge that is not a
  ///        classifier candidate edge. Not part of the regressor input (used by the dumper).
  bool appendCandidate(const GraphIndex& index,
                       std::span<const xAOD::MuonSegment* const> segments,
                       const Options& opt, TrackGraphBatch& batch,
                       CandidateStats* stats = nullptr,
                       std::vector<float>* edgeScores = nullptr);

}  // namespace MuonML::TrackGraph

#endif
