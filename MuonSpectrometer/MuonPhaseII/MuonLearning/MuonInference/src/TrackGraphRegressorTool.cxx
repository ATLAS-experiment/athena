/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "TrackGraphRegressorTool.h"

#include "CxxUtils/checker_macros.h"

#include <onnxruntime_cxx_api.h>

#include <algorithm>
#include <array>
#include <numeric>
#include <sstream>

namespace {
  /// The regressor's node feature order when the model has no metadata: the edge classifier's.
  const std::vector<std::string> kDefaultNodeFeatureNames{
      "segmentPositionX_m", "segmentPositionY_m", "segmentPositionZ_m",
      "segmentDirectionX", "segmentDirectionY", "segmentDirectionZ",
      "bucket_chamberIndex", "bucket_layers", "bucket_sector", "bucket_segments"};

  /// JSON list of strings, or comma-separated (same formats as BucketInferenceToolBase)
  std::vector<std::string> parseNames(const std::string& raw) {
    std::vector<std::string> out;
    if (raw.find('[') != std::string::npos) {
      bool inQuote = false;
      std::string token;
      for (const char c : raw) {
        if (c == '"') {
          if (inQuote && !token.empty()) out.push_back(token);
          token.clear();
          inQuote = !inQuote;
        } else if (inQuote) {
          token.push_back(c);
        }
      }
      return out;
    }
    std::stringstream sstr{raw};
    std::string token;
    while (std::getline(sstr, token, ',')) {
      token.erase(0, token.find_first_not_of(" \t"));
      token.erase(token.find_last_not_of(" \t") + 1);
      if (!token.empty()) out.push_back(token);
    }
    return out;
  }
}  // namespace

namespace MuonML {

StatusCode TrackGraphRegressorTool::initialize() {
  ATH_CHECK(m_onnxSessionTool.retrieve());
  Ort::Session& session = m_onnxSessionTool->session();

  // I/O names must match the contract
  Ort::AllocatorWithDefaultOptions allocator;
  std::vector<std::string> inputs;
  for (std::size_t i = 0; i < session.GetInputCount(); ++i) {
    inputs.emplace_back(session.GetInputNameAllocated(i, allocator).get());
  }
  for (const std::string& expected : {m_inputNodeName.value(), m_inputEdgeIndexName.value(),
                                      m_inputEdgeAttrName.value(), m_inputBatchName.value(),
                                      m_inputGraphsName.value()}) {
    if (std::ranges::find(inputs, expected) == inputs.end()) {
      ATH_MSG_ERROR("The track regressor model has no input '" << expected
                    << "': not a trackgraph_batched_v1 model (re-export it with export_TrackGraph_onnx.py)");
      return StatusCode::FAILURE;
    }
  }

  Ort::ModelMetadata meta = session.GetModelMetadata();
  const auto lookup = [&](const char* key) -> std::string {
    auto value = meta.LookupCustomMetadataMapAllocated(key, allocator);
    return value ? std::string{value.get()} : std::string{};
  };
  const std::string contract = lookup("contract");
  if (!contract.empty() && contract != "trackgraph_batched_v1") {
    ATH_MSG_ERROR("Unsupported track regressor contract '" << contract << "'");
    return StatusCode::FAILURE;
  }
  m_nodeFeatureNames = parseNames(lookup("x_feature_names"));
  if (m_nodeFeatureNames.empty()) {
    ATH_MSG_WARNING("Track regressor model without x_feature_names metadata: assuming the edge "
                    "classifier's default node feature order");
    m_nodeFeatureNames = kDefaultNodeFeatureNames;
  }
  if (m_nodeFeatureNames.size() != TrackGraphBatch::kNodeFeatures) {
    ATH_MSG_ERROR("Track regressor expects " << m_nodeFeatureNames.size() << " node features, "
                  << TrackGraphBatch::kNodeFeatures << " are supported");
    return StatusCode::FAILURE;
  }
  // edge features: the v1 set, or the edge classifier's own (read from its graph, not recomputed)
  m_edgeFeatureNames = parseNames(lookup("edge_attr_feature_names"));
  if (m_edgeFeatureNames.empty()) {
    ATH_MSG_WARNING("Track regressor model without edge_attr_feature_names metadata: assuming the v1 "
                    "edge features");
    m_edgeFeatureNames = v1EdgeFeatureNames();
  }
  if (m_edgeFeatureNames.size() != TrackGraphBatch::kEdgeFeatures) {
    ATH_MSG_ERROR("Track regressor expects " << m_edgeFeatureNames.size() << " edge features, "
                  << TrackGraphBatch::kEdgeFeatures << " are supported");
    return StatusCode::FAILURE;
  }
  std::ostringstream edgeNames;
  for (const std::string& name : m_edgeFeatureNames) edgeNames << " " << name;
  ATH_MSG_INFO("Track regressor edge features:" << edgeNames.str()
               << (m_edgeFeatureNames == v1EdgeFeatureNames() ? " (v1 set)" : ""));
  ATH_MSG_INFO("Track regressor: run_id='" << lookup("run_id") << "', layer_type='" << lookup("layer_type")
               << "', pt_transform='" << lookup("pt_transform") << "', checkpoint='" << lookup("checkpoint") << "'");
  if (!m_sigmaOutputName.value().empty()) {
    for (std::size_t i = 0; i < session.GetOutputCount(); ++i) {
      m_readSigma |= session.GetOutputNameAllocated(i, allocator).get() == m_sigmaOutputName.value();
    }
    if (m_readSigma) {
      ATH_MSG_INFO("Track regressor: reading sigma(q/p) from output '" << m_sigmaOutputName.value() << "'");
    } else {
      ATH_MSG_WARNING("Track regressor model has no output '" << m_sigmaOutputName.value()
                      << "' (no uncertainty head): no sigma(q/p)");
    }
  }
  return StatusCode::SUCCESS;
}

StatusCode TrackGraphRegressorTool::predict(const EventContext&, const TrackGraphBatch& batch,
                                            std::vector<TrackGraphPrediction>& predictions) const {
  predictions.clear();
  if (batch.nGraphs == 0 || batch.nNodes() == 0) return StatusCode::SUCCESS;
  const std::size_t nNodes = batch.nNodes(), nEdges = batch.nEdges();
  if (batch.nodeFeatures.size() != nNodes * TrackGraphBatch::kNodeFeatures ||
      batch.edgeDst.size() != nEdges ||
      batch.edgeFeatures.size() != nEdges * TrackGraphBatch::kEdgeFeatures) {
    ATH_MSG_ERROR("Inconsistent track-graph batch: nodes=" << nNodes << ", node features="
                  << batch.nodeFeatures.size() << ", edges=" << nEdges << "/" << batch.edgeDst.size()
                  << ", edge features=" << batch.edgeFeatures.size());
    return StatusCode::FAILURE;
  }

  // edge_index is row-major [2, E]
  std::vector<std::int64_t> edgeIndex;
  edgeIndex.reserve(2 * nEdges + 1);
  edgeIndex.insert(edgeIndex.end(), batch.edgeSrc.begin(), batch.edgeSrc.end());
  edgeIndex.insert(edgeIndex.end(), batch.edgeDst.begin(), batch.edgeDst.end());
  std::vector<std::int64_t> graphs(batch.nGraphs);
  std::iota(graphs.begin(), graphs.end(), 0);
  // ONNX Runtime wants a valid data pointer also for empty tensors
  std::array<float, TrackGraphBatch::kEdgeFeatures> emptyEdgeAttr{};
  edgeIndex.push_back(0);

  Ort::MemoryInfo memInfo = Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU);
  const std::array<std::int64_t, 2> xShape{static_cast<std::int64_t>(nNodes),
                                           static_cast<std::int64_t>(TrackGraphBatch::kNodeFeatures)};
  const std::array<std::int64_t, 2> eiShape{2, static_cast<std::int64_t>(nEdges)};
  const std::array<std::int64_t, 2> eaShape{static_cast<std::int64_t>(nEdges),
                                            static_cast<std::int64_t>(TrackGraphBatch::kEdgeFeatures)};
  const std::array<std::int64_t, 1> batchShape{static_cast<std::int64_t>(nNodes)};
  const std::array<std::int64_t, 1> graphsShape{static_cast<std::int64_t>(batch.nGraphs)};

  // ONNX Runtime takes non-const pointers but does not modify the inputs.
  ATLAS_THREAD_SAFE float* xData = const_cast<float*>(batch.nodeFeatures.data());
  ATLAS_THREAD_SAFE float* eaData = nEdges ? const_cast<float*>(batch.edgeFeatures.data()) : emptyEdgeAttr.data();
  ATLAS_THREAD_SAFE std::int64_t* batchData = const_cast<std::int64_t*>(batch.nodeGraph.data());
  std::vector<Ort::Value> inputs;
  inputs.reserve(5);
  inputs.emplace_back(Ort::Value::CreateTensor<float>(memInfo, xData, batch.nodeFeatures.size(),
                                                      xShape.data(), xShape.size()));
  inputs.emplace_back(Ort::Value::CreateTensor<std::int64_t>(memInfo, edgeIndex.data(), 2 * nEdges,
                                                             eiShape.data(), eiShape.size()));
  inputs.emplace_back(Ort::Value::CreateTensor<float>(memInfo, eaData, nEdges * TrackGraphBatch::kEdgeFeatures,
                                                      eaShape.data(), eaShape.size()));
  inputs.emplace_back(Ort::Value::CreateTensor<std::int64_t>(memInfo, batchData, nNodes,
                                                             batchShape.data(), batchShape.size()));
  inputs.emplace_back(Ort::Value::CreateTensor<std::int64_t>(memInfo, graphs.data(), graphs.size(),
                                                             graphsShape.data(), graphsShape.size()));
  const std::array<const char*, 5> inputNames{
      m_inputNodeName.value().c_str(), m_inputEdgeIndexName.value().c_str(),
      m_inputEdgeAttrName.value().c_str(), m_inputBatchName.value().c_str(),
      m_inputGraphsName.value().c_str()};
  const std::array<const char*, 2> outputNames{m_outputName.value().c_str(), m_sigmaOutputName.value().c_str()};
  const std::size_t nOutputs = m_readSigma ? 2 : 1;

  Ort::RunOptions runOptions;
  runOptions.SetRunLogSeverityLevel(ORT_LOGGING_LEVEL_ERROR);
  std::vector<Ort::Value> outputs = m_onnxSessionTool->session().Run(
      runOptions, inputNames.data(), inputs.data(), inputs.size(), outputNames.data(), nOutputs);
  if (outputs.size() != nOutputs) {
    ATH_MSG_ERROR("Track regressor returned " << outputs.size() << " outputs, expected " << nOutputs);
    return StatusCode::FAILURE;
  }
  const auto info = outputs.front().GetTensorTypeAndShapeInfo();
  const std::vector<std::int64_t> shape = info.GetShape();
  if (shape.size() != 2 || shape[0] != static_cast<std::int64_t>(batch.nGraphs) || shape[1] != 3) {
    ATH_MSG_ERROR("Track regressor output has an unexpected shape (rank " << shape.size()
                  << "), expected [" << batch.nGraphs << ", 3]");
    return StatusCode::FAILURE;
  }
  const float* out = outputs.front().GetTensorData<float>();
  predictions.resize(batch.nGraphs);
  for (std::size_t g = 0; g < batch.nGraphs; ++g) {
    predictions[g] = TrackGraphPrediction{out[3 * g], out[3 * g + 1], out[3 * g + 2]};
  }
  if (m_readSigma) {
    const std::vector<std::int64_t> sigmaShape = outputs[1].GetTensorTypeAndShapeInfo().GetShape();
    std::int64_t nSigma = 1;
    for (const std::int64_t n : sigmaShape) nSigma *= n;
    if (sigmaShape.empty() || sigmaShape[0] != static_cast<std::int64_t>(batch.nGraphs) ||
        nSigma != static_cast<std::int64_t>(batch.nGraphs)) {
      ATH_MSG_ERROR("Track regressor output '" << m_sigmaOutputName.value() << "' has an unexpected shape, expected ["
                    << batch.nGraphs << "]");
      return StatusCode::FAILURE;
    }
    const float* sigma = outputs[1].GetTensorData<float>();
    for (std::size_t g = 0; g < batch.nGraphs; ++g) {
      predictions[g].sigmaQOverP = sigma[g];
    }
  }
  return StatusCode::SUCCESS;
}

}  // namespace MuonML
