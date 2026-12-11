/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef SICLUSTERIZATIONTOOL_PIXELCLUSTERNNLAYOUT_H
#define SICLUSTERIZATIONTOOL_PIXELCLUSTERNNLAYOUT_H

namespace InDet::PixelClusterNN {
/// Model input/output contract; V1 = nn-01-01-01 (charges scaled in graph, inputs 65/66 are angles).
enum class Version : unsigned { V1 = 1 };

/// ONNX metadata_props key holding the version number; files without it are V1.
inline constexpr const char* versionMetadataKey = "pixel_nn_version";

/// ITk V1 tensor layout, independent of the inference backend.
enum class InputIndex : int {
  chargeOffset = 0,
  windowSize = 7,
  center = (windowSize - 1) / 2,  // this should be index of center point
  halfSize = center,
  chargeEnd = windowSize * windowSize,
  pitchYOffset = chargeEnd,
  pitchXOffset = pitchYOffset + windowSize,
  layer = pitchXOffset + windowSize,
  bec = layer + 1,
  phi = bec + 1,
  theta = phi + 1,
  totalSize = theta + 1
};

enum class NumberOutputIndex : unsigned { oneParticle, twoParticles, threeParticles, totalSize };

/// Each position network returns one tuple per particle.
enum class PositionOutputIndex : int {
  probabilityOffset = 0,
  xOffset = 1,
  yOffset = 2,
  xPrecOffset = 3,
  yPrecOffset = 4,
  stride = yPrecOffset + 1  ///< Values per particle; the tensor contains one to three tuples.
};
}  // namespace InDet::PixelClusterNN
#endif
