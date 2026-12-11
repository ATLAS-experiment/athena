/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef SICLUSTERIZATIONTOOL_IPIXELCLUSTERNN_H
#define SICLUSTERIZATIONTOOL_IPIXELCLUSTERNN_H

#include "SiClusterizationTool/PixelClusterNNLayout.h"
#include <array>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace InDet {
/// Backend-independent batch-one inference for the ITk pixel tensor layout.
class IPixelClusterNN {
public:
  using Version = PixelClusterNN::Version;
  using InputIndex = PixelClusterNN::InputIndex;
  using NumberOutputIndex = PixelClusterNN::NumberOutputIndex;
  using PositionOutputIndex = PixelClusterNN::PositionOutputIndex;
  using InputVector = std::array<float, static_cast<unsigned>(InputIndex::totalSize)>;
  using NumberOutputVector = std::array<float, static_cast<unsigned>(NumberOutputIndex::totalSize)>;
  static constexpr unsigned PositionStride = static_cast<unsigned>(PositionOutputIndex::stride);
  /// Capacity for three particles; outputSize() gives the active length.
  using PositionOutputBuffer = std::array<float, NumberOutputVector{}.size() * PositionStride>;

  /// Charge grid of the input tensor, in pixels.
  struct GridSize {
    unsigned rows = 0, cols = 0;
    bool operator==(const GridSize&) const = default;
  };
  static constexpr GridSize LayoutGridSize{static_cast<unsigned>(InputIndex::windowSize),
                                           static_cast<unsigned>(InputIndex::windowSize)};

  enum class Model : unsigned { Number, Position1, Position2, Position3 };
  static constexpr std::array models{Model::Number, Model::Position1, Model::Position2, Model::Position3};

  /// For reflection only (logging, tests); results must not depend on it.
  enum class Backend : unsigned { OnnxRuntime };

  static std::string_view name(Model model);
  static std::string_view name(Backend backend);

  virtual ~IPixelClusterNN() = default;
  virtual Backend backend() const = 0;
  Model model() const { return m_model; }
  Version version() const { return m_version; }
  unsigned outputSize() const { return m_outputSize; }
  GridSize gridSize() const { return m_gridSize; }
  virtual void infer(std::span<const float> input, std::span<float> output) const = 0;
  /// Summary for logging, e.g. "pos2 (OnnxRuntime, V1, 7x7)".
  std::string toString() const;

protected:
  // The tensor buffers are sized for the layout grid, so other grids are rejected.
  explicit IPixelClusterNN(Model model, Version version = Version::V1, GridSize grid = LayoutGridSize)
      : m_model(model), m_version(version), m_outputSize(outputs(model)), m_gridSize(grid) {
    if (grid != LayoutGridSize) throw std::invalid_argument("Unsupported pixel NN grid size");
  }
  const Model m_model;
  const Version m_version;
  const unsigned m_outputSize;
  const GridSize m_gridSize;

private:
  static unsigned outputs(Model model) {
    switch (model) {
      case Model::Number: return NumberOutputVector{}.size();
      case Model::Position1: return PositionStride;
      case Model::Position2: return 2 * PositionStride;
      case Model::Position3: return PositionOutputBuffer{}.size();
    }
    //coverity[UNREACHABLE]
    throw std::invalid_argument("Invalid pixel NN model");
  }
};
}  // namespace InDet
#endif
