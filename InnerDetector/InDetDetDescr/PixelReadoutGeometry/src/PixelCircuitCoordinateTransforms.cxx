/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
  */
#include "PixelReadoutGeometry/PixelCircuitCoordinateTransforms.h"
#include "PixelReadoutGeometry/PixelCircuitCoordinateTransformsImpl.h"
#include <stdexcept>
#include <format>

namespace InDetDD {
PixelModuleLayout getPixelModuleLayout(PixelReadoutTechnology readoutTechnology,
                                       int circuitsPerEta,
                                       int columnsPerCircuit,
                                       bool mirrored) {
   switch (readoutTechnology) {
   case PixelReadoutTechnology::FEI3: {
      return mirrored ? PixelModuleLayout::kFEI3Mirrored : PixelModuleLayout::kFEI3;
   }
   case PixelReadoutTechnology::FEI4: {
      if (circuitsPerEta==2 && columnsPerCircuit==80) {
         return PixelModuleLayout::kFEI4;
      }
      else if (circuitsPerEta==1 && (columnsPerCircuit==336)) {
         return mirrored ? PixelModuleLayout::kDBMRotated :  PixelModuleLayout::kDBM;
      }
      else if (circuitsPerEta==1 && (columnsPerCircuit==80)) {
         return PixelModuleLayout::kFEI4Single;
      }
      throw std::runtime_error(std::format("Unknown module layout, with FEI4 readout technology, {} circuits in eta direction, and {} columns",
                                           circuitsPerEta, columnsPerCircuit));
   }
   case PixelReadoutTechnology::RD53: {
      if (circuitsPerEta==2 && (columnsPerCircuit==400 || columnsPerCircuit==800)) {
         return PixelModuleLayout::kITkQuad;
      }
      else if (circuitsPerEta==1 && columnsPerCircuit==200) {
         return PixelModuleLayout::kITkSingleChipBarrel;
      }
      else if (circuitsPerEta==1 && (columnsPerCircuit==400 || columnsPerCircuit==384)) {
         return PixelModuleLayout::kITkSingleChipRing;
      }
      throw std::runtime_error(std::format("Unknown module layout, with RD53 readout technology, {} circuits in eta direction, and {} columns",
                                           circuitsPerEta, columnsPerCircuit));
   }
   case PixelReadoutTechnology::NONE:
   case PixelReadoutTechnology::N_TECHNOLOGIES: {
      throw std::runtime_error("Unknown pixel readout technology. Unhandled!");
   }
   }
   throw std::runtime_error("Unknown .");
   return PixelModuleLayout::kITkQuad;
}

std::function<std::array<InDetDD::PixelDiodeTree::IndexType,2>(const PixelReadoutScheme &,
                                                               const std::array<std::int16_t,3> &)>
createPixelCircuitToDiodeCoordinateTransform(PixelModuleLayout type) {
   switch (type) {
   case PixelModuleLayout::kFEI3:
      return createMultiCircuitTransformCircuitToDiode<PixelModuleLayout::kFEI3>();
   case PixelModuleLayout::kFEI3Mirrored:
      return createMultiCircuitTransformCircuitToDiode<PixelModuleLayout::kFEI3Mirrored>();
   case PixelModuleLayout::kFEI4:
      return createMultiCircuitTransformCircuitToDiode<PixelModuleLayout::kFEI4>();
   case PixelModuleLayout::kDBM:
      return createMultiCircuitTransformCircuitToDiode<PixelModuleLayout::kDBM>();
   case PixelModuleLayout::kDBMRotated:
      return createMultiCircuitTransformCircuitToDiode<PixelModuleLayout::kDBMRotated>();
   case PixelModuleLayout::kFEI4Single:
      return createSingleCircuitTransformCircuitToDiode<PixelModuleLayout::kFEI4>();
   case PixelModuleLayout::kITkQuad:
      return createMultiCircuitTransformCircuitToDiode<PixelModuleLayout::kITkQuad>();
   case PixelModuleLayout::kITkSingleChipBarrel:
      return createSingleCircuitTransformCircuitToDiode<PixelModuleLayout::kITkSingleChipBarrel>();
   case PixelModuleLayout::kITkSingleChipRing:
      return createSingleCircuitTransformCircuitToDiode<PixelModuleLayout::kITkSingleChipRing>();
   }
   // cannot be reached all possible types are handled. The compiler should understand that but does not ....
   throw std::runtime_error("No to and from circuit coordinate transform for given pixel module layout.");
   return {};
}

std::function< std::array<std::int16_t,3>(const PixelReadoutScheme &,
                                          const std::array<InDetDD::PixelDiodeTree::IndexType,2> &) >
createPixelDiodeToCircuitCoordinateTransform(PixelModuleLayout type) {
   switch (type) {
   case PixelModuleLayout::kFEI3:
      return createMultiCircuitTransformDiodeToCircuit<PixelModuleLayout::kFEI3>();
   case PixelModuleLayout::kFEI3Mirrored:
      return createMultiCircuitTransformDiodeToCircuit<PixelModuleLayout::kFEI3Mirrored>();
   case PixelModuleLayout::kFEI4:
      return createMultiCircuitTransformDiodeToCircuit<PixelModuleLayout::kFEI4>();
   case PixelModuleLayout::kDBM:
      return createMultiCircuitTransformDiodeToCircuit<PixelModuleLayout::kDBM>();
   case PixelModuleLayout::kDBMRotated:
      return createMultiCircuitTransformDiodeToCircuit<PixelModuleLayout::kDBMRotated>();
   case PixelModuleLayout::kFEI4Single:
      return createSingleChipTransformDiodeToCircuit<PixelModuleLayout::kFEI4>();
   case PixelModuleLayout::kITkQuad:
      return createMultiCircuitTransformDiodeToCircuit<PixelModuleLayout::kITkQuad>();
   case PixelModuleLayout::kITkSingleChipBarrel:
      return createSingleChipTransformDiodeToCircuit<PixelModuleLayout::kITkSingleChipBarrel>();
   case PixelModuleLayout::kITkSingleChipRing:
      return createSingleChipTransformDiodeToCircuit<PixelModuleLayout::kITkSingleChipRing>();
   }
   // cannot be reached all possible types are handled. The compiler should understand that but does not ....
   throw std::runtime_error("No to and from circuit coordinate transform for given pixel module layout.");
   return {};
}

}
