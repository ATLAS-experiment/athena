/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONINFERENCEINTERFACES_ITRACKGRAPHREGRESSORTOOL_H
#define MUONINFERENCEINTERFACES_ITRACKGRAPHREGRESSORTOOL_H

#include "GaudiKernel/EventContext.h"
#include "GaudiKernel/IAlgTool.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace MuonML {

  /// Names of the v1 edge features (SegmentEdgeGraph::edgeFeatures), the input of the first
  /// track regressors
  inline const std::vector<std::string>& v1EdgeFeatureNames() {
    static const std::vector<std::string> names{"deltaPositionX_m", "deltaPositionY_m", "deltaPositionZ_m",
                                                "distance_m", "cos_opening_angle", "same_chamber", "same_sector"};
    return names;
  }

  /// Several small track-candidate graphs packed into one disjoint graph (one ONNX call).
  struct TrackGraphBatch {
    static constexpr std::size_t kNodeFeatures = 10;  //!< pos_m(3), dir(3), bucket(4)
    /// v1 set: dpos_m(3), dist_m, cos, same_chamber, same_sector; or the edge classifier's own
    /// (e.g. v2: dR_m, meanR*dPhi_m, dz_m, dist_m, cos, min|u.d|, same_sector)
    static constexpr std::size_t kEdgeFeatures = 7;
    std::vector<float> nodeFeatures{};   //!< [N, kNodeFeatures]
    std::vector<std::int64_t> nodeGraph{};  //!< [N] graph index of every node
    std::vector<std::int64_t> edgeSrc{};    //!< [E] directed edges, batch node indices
    std::vector<std::int64_t> edgeDst{};    //!< [E]
    std::vector<float> edgeFeatures{};      //!< [E, kEdgeFeatures]
    std::size_t nGraphs{0};

    std::size_t nNodes() const { return nodeGraph.size(); }
    std::size_t nEdges() const { return edgeSrc.size(); }
    void clear() {
      nodeFeatures.clear();
      nodeGraph.clear();
      edgeSrc.clear();
      edgeDst.clear();
      edgeFeatures.clear();
      nGraphs = 0;
    }
  };

  /// Regressed track parameters of one candidate graph (truth target: the model's target_definition
  /// metadata, the seed's front segment "ms" or the production vertex).
  struct TrackGraphPrediction {
    float ptq{0.f};  //!< pT / q [GeV]; negative for mu-
    float eta{0.f};
    float phi{0.f};
    /// sigma(q/p) [1/GeV] of models with an uncertainty head, read only if the tool's SigmaOutputName
    /// is set; < 0 if not available
    float sigmaQOverP{-1.f};
    double pt() const { return std::abs(ptq); }
    int charge() const { return ptq < 0.f ? -1 : 1; }
    /// Momentum [GeV] from the regressed pT and eta
    double p() const { return pt() * std::cosh(eta); }
    /// Whether the model gave a usable sigma(q/p)
    bool hasSigmaQOverP() const { return sigmaQOverP > 0.f && std::isfinite(sigmaQOverP); }
  };

  /**
   * @brief Interface of the GNN track regressor (q/pT, eta, phi) of track-candidate graphs.
   *
   * The ONNX contract ("trackgraph_batched_v1", MuonMLTracking/export_TrackGraph_onnx.py) takes
   * x [N,10], edge_index [2,E], edge_attr [E,7], batch [N], graphs [G] and returns [G,3].
   */
  class ITrackGraphRegressorTool : virtual public IAlgTool {
  public:
    virtual ~ITrackGraphRegressorTool() = default;
    DeclareInterfaceID(ITrackGraphRegressorTool, 1, 0);

    /// One prediction per graph of @p batch, in graph order. An empty batch gives no call.
    virtual StatusCode predict(const EventContext& ctx, const TrackGraphBatch& batch,
                               std::vector<TrackGraphPrediction>& predictions) const = 0;

    /// Node feature order the model expects (ONNX metadata x_feature_names).
    virtual const std::vector<std::string>& nodeFeatureNames() const = 0;

    /// Edge features the model expects (ONNX metadata edge_attr_feature_names; the v1 set
    /// if the model has none). The edge classifier's own set reads its features without recomputing.
    virtual const std::vector<std::string>& edgeFeatureNames() const = 0;
  };

}  // namespace MuonML

#endif
