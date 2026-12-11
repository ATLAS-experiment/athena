/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "PixelClusterNNCondAlg.h"
#include "AthenaKernel/IOVInfiniteRange.h"
#include "PathResolver/PathResolver.h"
#include "SiClusterizationTool/PixelClusterNNFactory.h"

namespace InDet {
StatusCode PixelClusterNNCondAlg::initialize() {
  ATH_CHECK(m_onnxSvc.retrieve());
  ATH_CHECK(m_writeKey.initialize());
  if (m_modelPaths.value().size() != IPixelClusterNN::models.size()) {
    ATH_MSG_FATAL("ModelPaths must provide the number and all three position networks");
    return StatusCode::FAILURE;
  }
  return StatusCode::SUCCESS;
}

StatusCode PixelClusterNNCondAlg::execute(const EventContext& ctx) const {
  SG::WriteCondHandle<PixelClusterNNCollection> handle(m_writeKey, ctx);
  if (handle.isValid()) return StatusCode::SUCCESS;

  using Model = IPixelClusterNN::Model;
  auto collection = std::make_unique<PixelClusterNNCollection>();
  auto& c = *collection;
  if (!(c.number = load(Model::Number)) || !(c.position1 = load(Model::Position1)) ||
      !(c.position2 = load(Model::Position2)) || !(c.position3 = load(Model::Position3))) {
    return StatusCode::FAILURE;
  }
  handle.addDependency(IOVInfiniteRange::infiniteRunLB());
  ATH_CHECK(handle.record(std::move(collection)));
  return StatusCode::SUCCESS;
}

std::unique_ptr<const IPixelClusterNN> PixelClusterNNCondAlg::load(IPixelClusterNN::Model model) const {
  const auto& path = m_modelPaths.value()[static_cast<unsigned>(model)];
  std::string resolved = PathResolver::find_calib_file(path);
  if (resolved.empty()) resolved = path;
  std::unique_ptr<const IPixelClusterNN> network;
  try {
    network = loadPixelClusterNN(m_onnxSvc->env(), resolved, model);
  } catch (const std::exception& e) {
    ATH_MSG_FATAL("Failed to load pixel NN " << path << ": " << e.what());
    return nullptr;
  }
  const auto version = static_cast<unsigned>(network->version());
  if (version != m_version.value()) {
    ATH_MSG_FATAL("Pixel NN " << path << " has version " << version << ", expected " << m_version.value());
    return nullptr;
  }
  ATH_MSG_INFO("Pixel NN " << path << ": " << network->toString());
  return network;
}
}  // namespace InDet
