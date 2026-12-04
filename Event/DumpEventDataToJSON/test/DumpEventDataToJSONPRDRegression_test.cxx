/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#undef NDEBUG
#include "JSONEventDataSerializer/PRDSerializer.h"

#include "InDetPrepRawData/PixelCluster.h"
#include "InDetPrepRawData/SiWidth.h"

#include <cassert>

int main() {
  const InDet::PixelCluster pixel(
      Identifier(123456789), Amg::Vector2D::Zero(),
      Amg::Vector3D(1.25, -2.5, 3.75), {}, 0, {}, {}, InDet::SiWidth(),
      nullptr, Amg::MatrixX(), -1., -1., false, 0., 0.);

  // Characterize the object produced by the original generic PRD conversion
  // in DumpEventDataToJsonAlg::getData.
  const nlohmann::json legacy = {
      {"pos",
       {pixel.globalPosition().x(), pixel.globalPosition().y(),
        pixel.globalPosition().z()}},
      {"id", pixel.identify().get_compact()}};

  assert(JSON::serializePRD(pixel) == legacy);
  assert(legacy == nlohmann::json(
                       {{"pos", {1.25, -2.5, 3.75}},
                        {"id", 123456789ull << 32}}));
  assert(JSON::serializePRDs({&pixel}) ==
         nlohmann::json::array({legacy}));
  return 0;
}
