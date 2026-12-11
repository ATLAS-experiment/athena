/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "SiClusterizationTool/IPixelClusterNN.h"
#include <format>

namespace InDet {
std::string_view IPixelClusterNN::name(Model model) {
  switch (model) {
    case Model::Number: return "number";
    case Model::Position1: return "pos1";
    case Model::Position2: return "pos2";
    case Model::Position3: return "pos3";
  }
  //coverity[UNREACHABLE]
  throw std::invalid_argument("Invalid pixel NN model");
}

std::string_view IPixelClusterNN::name(Backend backend) {
  switch (backend) {
    case Backend::OnnxRuntime: return "OnnxRuntime";
  }
  //coverity[UNREACHABLE]
  throw std::invalid_argument("Invalid pixel NN backend");
}

std::string IPixelClusterNN::toString() const {
  return std::format("{} ({}, V{}, {}x{})", name(m_model), name(backend()),
                     static_cast<unsigned>(m_version), m_gridSize.rows, m_gridSize.cols);
}
}  // namespace InDet
