/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "JSONEventDataSerializer/PRDSerializer.h"

#include "InDetPrepRawData/PixelCluster.h"
#include "InDetPrepRawData/SiWidth.h"

#include <cassert>
#include <cmath>
#include <utility>
#include <vector>

namespace {

Identifier makeIdentifier(Identifier::value_type value) {
  Identifier identifier;
  identifier.set_literal(value);
  return identifier;
}

InDet::PixelCluster makePixelCluster(Identifier id,
                                     const Amg::Vector3D& position) {
  return InDet::PixelCluster(
      id, Amg::Vector2D::Zero(), position, {}, 0, {}, {}, InDet::SiWidth(),
      nullptr, Amg::MatrixX(), -1., -1., false, 0., 0.);
}

} // namespace

int main() {
  const InDet::PixelCluster first =
      makePixelCluster(makeIdentifier(123456789),
                       {1.25, -2.5, 3.75});
  const InDet::PixelCluster second =
      makePixelCluster(makeIdentifier(987654321),
                       {-4., 5.5, 6.25});

  const nlohmann::json expectedFirst = {
      {"pos", {1.25, -2.5, 3.75}}, {"id", 123456789}};
  assert(JSON::serializePRD(first) == expectedFirst);
  assert(JSON::serializeIdentifier(first.identify()) == "0x75bcd15");

  const std::vector<const Trk::PrepRawData*> input{&first, nullptr, &second};
  const nlohmann::json expected = nlohmann::json::array(
      {expectedFirst,
       {{"pos", {-4., 5.5, 6.25}}, {"id", 987654321}}});
  assert(JSON::serializePRDs(input) == expected);
  assert(JSON::serializePRDs({}) == nlohmann::json::array());

  Amg::MatrixX covariance(2, 2);
  covariance << 0.0002, 0., 0., 0.0052;
  InDet::PixelCluster detailed(
      Identifier(0x208845066000000ULL), Amg::Vector2D(5.4806, 3.5972),
      Amg::Vector3D(-19.8368, -30.3378, 260.682),
      {Identifier(0x208845066000000ULL),
       Identifier(0x208845068000000ULL)},
      4, {10, 20}, {30000.F, 39260.F},
      InDet::SiWidth(Amg::Vector2D(3., 7.),
                     Amg::Vector2D(0.15, 1.75)), nullptr,
      std::move(covariance), 0.544497F, 0.320584F, true, 0.2F, 0.4F);
  detailed.setHashAndIndex(332, 1);

  const nlohmann::json details = JSON::serializePRDDetails(detailed);
  assert(details["id"] == "0x208845066000000");
  assert(details["objectType"] == "PixelCluster");
  assert(details["pos"] ==
         nlohmann::json({-19.8368, -30.3378, 260.682}));
  assert(details["localPosition"] == nlohmann::json({5.4806, 3.5972}));
  assert(details["localCovariance"] ==
         nlohmann::json({{0.0002, 0.}, {0., 0.0052}}));
  assert(details["collectionHash"] == 332);
  assert(details["indexInCollection"] == 1);
  assert(details["rdoIdentifiers"] ==
         nlohmann::json({"0x208845066000000", "0x208845068000000"}));
  assert(details["pixel"]["totalToT"] == 30);
  assert(details["pixel"]["totalCharge"] == 69260.F);
  assert(details["pixel"]["isSplit"] == true);
  assert(details["pixel"]["width"] ==
         nlohmann::json({{"columns", 3.}, {"rows", 7.},
                         {"phi", 0.15}, {"rz", 1.75}}));

  return 0;
}
