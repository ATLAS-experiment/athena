/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "JSONEventDataSerializer/PRDSerializer.h"

#include "InDetPrepRawData/SiCluster.h"
#include "InDetPrepRawData/PixelCluster.h"
#include "InDetPrepRawData/TRT_DriftCircle.h"
#include "MuonPrepRawData/CscPrepData.h"
#include "MuonPrepRawData/CscStripPrepData.h"
#include "MuonPrepRawData/MMPrepData.h"
#include "MuonPrepRawData/MdtPrepData.h"
#include "MuonPrepRawData/RpcPrepData.h"
#include "MuonPrepRawData/TgcPrepData.h"
#include "MuonPrepRawData/sTgcPrepData.h"
#include "TrkPrepRawData/PrepRawData.h"
#include "TrkSurfaces/Surface.h"

#include <stdexcept>
#include <iomanip>
#include <sstream>
#include <utility>

namespace {

template <class PRD>
nlohmann::json serializeConcretePRD(const Trk::PrepRawData& prd) {
  const auto& concrete = static_cast<const PRD&>(prd);
  const Amg::Vector3D& position = concrete.globalPosition();
  return {{"pos", {position.x(), position.y(), position.z()}},
          {"id", prd.identify().get_compact()}};
}

nlohmann::json serializeTRTDriftCircle(const Trk::PrepRawData& prd) {
  const auto& driftCircle =
      static_cast<const InDet::TRT_DriftCircle&>(prd);
  if (!driftCircle.detectorElement()) {
    throw std::invalid_argument(
        "Cannot serialize TRT_DriftCircle without a detector element");
  }
  const Trk::Surface& surface =
      driftCircle.detectorElement()->surface(driftCircle.identify());
  const Amg::Vector3D position =
      surface.localToGlobal(driftCircle.localPosition());
  return {{"pos", {position.x(), position.y(), position.z()}},
          {"id", prd.identify().get_compact()}};
}

const char* prdTypeName(Trk::PrepRawDataType type) {
  using Type = Trk::PrepRawDataType;
  switch (type) {
  case Type::SiCluster: return "SiCluster";
  case Type::PixelCluster: return "PixelCluster";
  case Type::SCT_Cluster: return "SCT_Cluster";
  case Type::TRT_DriftCircle: return "TRT_DriftCircle";
  case Type::HGTD_Cluster: return "HGTD_Cluster";
  case Type::PlanarCluster: return "PlanarCluster";
  case Type::MdtPrepData: return "MdtPrepData";
  case Type::CscStripPrepData: return "CscStripPrepData";
  case Type::CscPrepData: return "CscPrepData";
  case Type::MMPrepData: return "MMPrepData";
  case Type::RpcPrepData: return "RpcPrepData";
  case Type::TgcPrepData: return "TgcPrepData";
  case Type::sTgcPrepData: return "sTgcPrepData";
  }
  return "PrepRawData";
}

} // namespace

namespace JSON {

std::string serializeIdentifier(const Identifier& identifier) {
  std::ostringstream stream;
  stream << "0x" << std::hex << identifier.get_compact();
  return stream.str();
}

nlohmann::json serializePRD(const Trk::PrepRawData& prd) {
  using Type = Trk::PrepRawDataType;
  switch (prd.prdType()) {
  case Type::SiCluster:
  case Type::PixelCluster:
  case Type::SCT_Cluster:
    return serializeConcretePRD<InDet::SiCluster>(prd);
  case Type::TRT_DriftCircle:
    return serializeTRTDriftCircle(prd);
  case Type::MdtPrepData:
    return serializeConcretePRD<Muon::MdtPrepData>(prd);
  case Type::CscStripPrepData:
    return serializeConcretePRD<Muon::CscStripPrepData>(prd);
  case Type::CscPrepData:
    return serializeConcretePRD<Muon::CscPrepData>(prd);
  case Type::MMPrepData:
    return serializeConcretePRD<Muon::MMPrepData>(prd);
  case Type::RpcPrepData:
    return serializeConcretePRD<Muon::RpcPrepData>(prd);
  case Type::TgcPrepData:
    return serializeConcretePRD<Muon::TgcPrepData>(prd);
  case Type::sTgcPrepData:
    return serializeConcretePRD<Muon::sTgcPrepData>(prd);
  default:
    throw std::invalid_argument(
        std::string("JSON PRD serialization is not implemented for type ") +
        prdTypeName(prd.prdType()));
  }
}

nlohmann::json
serializePRDs(const std::vector<const Trk::PrepRawData*>& prds) {
  nlohmann::json result = nlohmann::json::array();
  for (const Trk::PrepRawData* prd : prds) {
    if (prd != nullptr) {
      result.push_back(serializePRD(*prd));
    }
  }
  return result;
}

nlohmann::json serializePRDDetails(const Trk::PrepRawData& prd) {
  nlohmann::json result = serializePRD(prd);
  result["id"] = serializeIdentifier(prd.identify());
  result["objectType"] = prdTypeName(prd.prdType());
  result["localPosition"] = {prd.localPosition().x(),
                             prd.localPosition().y()};

  result["localCovariance"] = nlohmann::json::array();
  for (Eigen::Index row = 0; row < prd.localCovariance().rows(); ++row) {
    nlohmann::json values = nlohmann::json::array();
    for (Eigen::Index column = 0; column < prd.localCovariance().cols();
         ++column) {
      values.push_back(prd.localCovariance()(row, column));
    }
    result["localCovariance"].push_back(std::move(values));
  }

  const IdentContIndex& index = prd.getHashAndIndex();
  if (index.isValid()) {
    result["collectionHash"] = index.collHash();
    result["indexInCollection"] = index.objIndex();
  }

  result["rdoIdentifiers"] = nlohmann::json::array();
  for (const Identifier& identifier : prd.rdoList()) {
    result["rdoIdentifiers"].push_back(serializeIdentifier(identifier));
  }

  if (prd.prdType() == Trk::PrepRawDataType::PixelCluster) {
    const auto& pixel = static_cast<const InDet::PixelCluster&>(prd);
    const InDet::SiWidth& width = pixel.width();
    result["pixel"] = {
        {"omegaX", pixel.omegax()},
        {"omegaY", pixel.omegay()},
        {"totalToT", pixel.totalToT()},
        {"totalCharge", pixel.totalCharge()},
        {"isSplit", pixel.isSplit()},
        {"splitProbability1", pixel.splitProbability1()},
        {"splitProbability2", pixel.splitProbability2()},
        {"isGanged", pixel.gangedPixel()},
        {"width",
         {{"columns", width.colRow().x()},
          {"rows", width.colRow().y()},
          {"phi", width.widthPhiRZ().x()},
          {"rz", width.widthPhiRZ().y()}}}};
  }
  return result;
}

} // namespace JSON
