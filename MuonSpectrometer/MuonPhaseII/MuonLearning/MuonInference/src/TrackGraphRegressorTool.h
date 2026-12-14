/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONINFERENCE_TRACKGRAPHREGRESSORTOOL_H
#define MUONINFERENCE_TRACKGRAPHREGRESSORTOOL_H

#include "AthOnnxInterfaces/IOnnxRuntimeSessionTool.h"
#include "AthenaBaseComps/AthAlgTool.h"
#include "Gaudi/Property.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonInferenceInterfaces/ITrackGraphRegressorTool.h"

#include <string>
#include <vector>

namespace MuonML {

  /**
   * @brief Runs the TrackGraph GNN regressor (pT/q, eta, phi) on a batch of track-candidate
   *        graphs in a single ONNX call.
   *
   * Model contract "trackgraph_batched_v1" (MuonMLTracking/export_TrackGraph_onnx.py):
   * inputs x [N,10], edge_index [2,E], edge_attr [E,7], batch [N], graphs [G]; output [G,3].
   */
  class TrackGraphRegressorTool final : public extends<AthAlgTool, ITrackGraphRegressorTool> {
  public:
    using base_class::base_class;

    StatusCode initialize() override;

    /// @copydoc ITrackGraphRegressorTool::predict
    StatusCode predict(const EventContext& ctx, const TrackGraphBatch& batch,
                       std::vector<TrackGraphPrediction>& predictions) const override;

    /// @copydoc ITrackGraphRegressorTool::nodeFeatureNames
    const std::vector<std::string>& nodeFeatureNames() const override { return m_nodeFeatureNames; }

    /// @copydoc ITrackGraphRegressorTool::edgeFeatureNames
    const std::vector<std::string>& edgeFeatureNames() const override { return m_edgeFeatureNames; }

  private:
    ToolHandle<AthOnnx::IOnnxRuntimeSessionTool> m_onnxSessionTool{this, "ModelSession", ""};
    Gaudi::Property<std::string> m_inputNodeName{this, "InputNodeName", "x"};
    Gaudi::Property<std::string> m_inputEdgeIndexName{this, "InputEdgeIndexName", "edge_index"};
    Gaudi::Property<std::string> m_inputEdgeAttrName{this, "InputEdgeAttrName", "edge_attr"};
    Gaudi::Property<std::string> m_inputBatchName{this, "InputBatchName", "batch"};
    Gaudi::Property<std::string> m_inputGraphsName{this, "InputGraphsName", "graphs"};
    Gaudi::Property<std::string> m_outputName{this, "OutputName", "prediction"};
    /// Optional second output: sigma(q/p) [1/GeV], [G] (models with an uncertainty head). Empty: not read
    Gaudi::Property<std::string> m_sigmaOutputName{this, "SigmaOutputName", "",
        "Output with the per-graph sigma(q/p) [1/GeV] (e.g. prediction_sigma); empty = not read"};
    bool m_readSigma{false};

    std::vector<std::string> m_nodeFeatureNames{};
    std::vector<std::string> m_edgeFeatureNames{};
  };

}  // namespace MuonML

#endif
