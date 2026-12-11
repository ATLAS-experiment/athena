/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "SiClusterizationTool/PixelClusterNNFactory.h"
#include "CxxUtils/checker_macros.h"
#include <onnxruntime_cxx_api.h>

#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace {
class OnnxPixelClusterNN final : public InDet::IPixelClusterNN {
public:
  OnnxPixelClusterNN(Ort::Env& env, const std::string& path, Model model)
      : OnnxPixelClusterNN(openSession(env, path), path, model) {}

  OnnxPixelClusterNN(std::unique_ptr<Ort::Session> session, const std::string& path, Model model)
      : IPixelClusterNN(model, sessionVersion(*session, path), sessionGridSize(*session)),
        m_session(std::move(session)) {
    auto checkShape = [&](const Ort::TypeInfo& type, std::size_t size) {
      const auto tensor = type.GetTensorTypeAndShapeInfo();
      const auto shape = tensor.GetShape();
      if (tensor.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT || shape.size() != 2 ||
          (shape[0] != 1 && shape[0] != -1) || (shape[1] != static_cast<int64_t>(size) && shape[1] != -1)) {
        throw std::runtime_error("Incompatible pixel NN input/output layout: " + path);
      }
    };
    checkShape(m_session->GetInputTypeInfo(0), InputVector{}.size());
    checkShape(m_session->GetOutputTypeInfo(0), outputSize());
    Ort::AllocatorWithDefaultOptions allocator;
    m_inputName = m_session->GetInputNameAllocated(0, allocator).get();
    m_outputName = m_session->GetOutputNameAllocated(0, allocator).get();
    // Also check dynamically declared shapes against the fixed pixel tensor contract.
    InputVector input{};
    PositionOutputBuffer output;
    infer(input, std::span(output).first(outputSize()));
  }

  Backend backend() const override { return Backend::OnnxRuntime; }

  void infer(std::span<const float> input, std::span<float> output) const override {
    if (input.size() != InputVector{}.size() || output.size() != outputSize()) {
      throw std::invalid_argument("Pixel NN: incorrect input/output size");
    }
    const std::array<int64_t, 2> inputShape{1, static_cast<int64_t>(input.size())};
    const std::array<int64_t, 2> outputShape{1, static_cast<int64_t>(output.size())};
    // ORT's tensor wrapper takes mutable storage; Run treats the input as read-only.
    float* inputData ATLAS_THREAD_SAFE = const_cast<float*>(input.data());
    auto x = Ort::Value::CreateTensor<float>(m_memory, inputData, input.size(),
                                             inputShape.data(), inputShape.size());
    auto y = Ort::Value::CreateTensor<float>(m_memory, output.data(), output.size(),
                                             outputShape.data(), outputShape.size());
    const char* inputName = m_inputName.c_str();
    const char* outputName = m_outputName.c_str();
    m_session->Run(Ort::RunOptions{nullptr}, &inputName, &x, 1, &outputName, &y, 1);
  }

private:
  static std::unique_ptr<Ort::Session> openSession(Ort::Env& env, const std::string& path) {
    Ort::SessionOptions options;
    options.SetIntraOpNumThreads(1).SetInterOpNumThreads(1).SetGraphOptimizationLevel(ORT_ENABLE_ALL);
    auto session = std::make_unique<Ort::Session>(env, path.c_str(), options);
    if (session->GetInputCount() != 1 || session->GetOutputCount() != 1) {
      throw std::runtime_error("Pixel NN requires one input and one output: " + path);
    }
    return session;
  }

  static Version sessionVersion(const Ort::Session& session, const std::string& path) {
    Ort::AllocatorWithDefaultOptions allocator;
    const auto value = session.GetModelMetadata().LookupCustomMetadataMapAllocated(
        InDet::PixelClusterNN::versionMetadataKey, allocator);
    if (!value) return Version::V1;
    const std::string_view text(value.get());
    unsigned number = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    if (error != std::errc{} || end != text.data() + text.size() || number != static_cast<unsigned>(Version::V1)) {
      throw std::runtime_error("Unsupported pixel NN version '" + std::string(text) + "': " + path);
    }
    return static_cast<Version>(number);
  }

  // Input is an n x n charge grid, n pitches per axis, layer, bec and two angles.
  static GridSize sessionGridSize(const Ort::Session& session) {
    const auto shape = session.GetInputTypeInfo(0).GetTensorTypeAndShapeInfo().GetShape();
    if (shape.size() != 2 || shape[1] < 4) return LayoutGridSize;  // dynamic or invalid; checked below
    const auto n = static_cast<unsigned>(std::lround(std::sqrt(static_cast<double>(shape[1] - 3)))) - 1;
    if (n * n + 2 * n + 4 != static_cast<uint64_t>(shape[1])) return {};
    return {n, n};
  }

  std::unique_ptr<Ort::Session> m_session;
  Ort::MemoryInfo m_memory = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
  std::string m_inputName, m_outputName;
};
}  // namespace

namespace InDet {
std::unique_ptr<const IPixelClusterNN> loadPixelClusterNN(Ort::Env& env, const std::string& path,
                                                          IPixelClusterNN::Model model) {
  return std::make_unique<const OnnxPixelClusterNN>(env, path, model);
}
}  // namespace InDet
