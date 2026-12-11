/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef SICLUSTERIZATIONTOOL_PIXELCLUSTERNNFACTORY_H
#define SICLUSTERIZATIONTOOL_PIXELCLUSTERNNFACTORY_H

#include "SiClusterizationTool/IPixelClusterNN.h"
#include <memory>
#include <string>

namespace Ort { struct Env; }
namespace InDet {
/// Load a pixel NN backed by ONNX Runtime; throws if the model does not match the tensor layout.
std::unique_ptr<const IPixelClusterNN> loadPixelClusterNN(Ort::Env& env, const std::string& path,
                                                          IPixelClusterNN::Model model);
}  // namespace InDet
#endif
