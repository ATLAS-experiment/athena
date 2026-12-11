/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef SICLUSTERIZATIONTOOL_PIXELCLUSTERNNCOLLECTION_H
#define SICLUSTERIZATIONTOOL_PIXELCLUSTERNNCOLLECTION_H

#include "AthenaKernel/CLASS_DEF.h"
#include "AthenaKernel/CondCont.h"
#include "SiClusterizationTool/IPixelClusterNN.h"
#include <memory>
#include <stdexcept>

namespace InDet {
struct PixelClusterNNCollection {
  std::unique_ptr<const IPixelClusterNN> number, position1, position2, position3;

  const IPixelClusterNN& at(IPixelClusterNN::Model model) const {
    using Model = IPixelClusterNN::Model;
    switch (model) {
      case Model::Number: return *number;
      case Model::Position1: return *position1;
      case Model::Position2: return *position2;
      case Model::Position3: return *position3;
    }
    //coverity[UNREACHABLE]
    throw std::invalid_argument("Invalid pixel NN model");
  }
};
}  // namespace InDet

CLASS_DEF(InDet::PixelClusterNNCollection, 1140884193, 1)
CONDCONT_DEF(InDet::PixelClusterNNCollection, 1151540361);
#endif
