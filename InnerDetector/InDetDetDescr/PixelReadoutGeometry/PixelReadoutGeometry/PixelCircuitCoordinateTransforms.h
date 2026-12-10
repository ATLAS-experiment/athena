/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
  */
#ifndef PIXELCIRCUITCOORDINATETRANSFORMS_H
#define PIXELCIRCUITCOORDINATETRANSFORMS_H

#include "ReadoutGeometryBase/PixelReadoutScheme.h"
// for index type
#include "ReadoutGeometryBase/PixelDiodeTree.h"
// for the readout technology
#include "PixelReadoutDefinitions/PixelReadoutDefinitions.h"

#include <array>
#include <cstdint>

namespace InDetDD {


// Pixel module layout class which defines the circuit layout on the module,
// and how rows and columns are numbered
enum class PixelModuleLayout {
   kFEI3,
   kFEI3Mirrored,// Pixel endcap
   kFEI4,        // IBL Planar
   kFEI4Single,  // IBL 3D
   kDBM,         // DBM A-side
   kDBMRotated,  // DBM C-side
   kITkQuad,
   kITkSingleChipBarrel, // ITk barrel triplet modules
   kITkSingleChipRing,   // ITk endcap triplet modules
};

/// Coordinate indices of the circuit coordinate triplet
enum class PixelCircuitCoordinates {
   kCircuit = 0,
   kRow = 1,
   kColumn =2
};

/// Coordinate indices of the coordinate coordinate doublet
enum class PixelDiodeCoordinates {
   kRow = 0,
   kColumn =1
};

/// Get the layout class of a certain module described by some of its properties.
/// @param readout_technology the readout technology of the circuit(s): FEI3, FEI4, RD53
/// @param circuitsPerEta number of circuits in eta-direction (circuit column direction in the barrel, row direction in end-cap(?))
/// @param columnsPerCircuit number of cells in eta-direction (circuit columns in the barrel, circuit rows in the end-cap (?))
/// @return the layout class.
/// The layout class specifies how the front-ends are organised on a module, and in which way columns
/// and rows are numbered.
PixelModuleLayout getPixelModuleLayout(PixelReadoutTechnology readoutTechnology,
                                       int circuitsPerEta,
                                       int columnsPerCircuit,
                                       bool mirrored);

/// create a transform from circuit coordinates chip, row, column to diode coordinates row, column
std::function<std::array<InDetDD::PixelDiodeTree::IndexType,2>(const PixelReadoutScheme &,
                                                               const std::array<std::int16_t,3> &)>
createPixelCircuitToDiodeCoordinateTransform(PixelModuleLayout type);

/// create a transform from diode coordinates row, column to circuit coordinates chip, row, column
std::function< std::array<std::int16_t,3>(const PixelReadoutScheme &,
                                          const std::array<InDetDD::PixelDiodeTree::IndexType,2> &) >
createPixelDiodeToCircuitCoordinateTransform(PixelModuleLayout type);

}
#endif
