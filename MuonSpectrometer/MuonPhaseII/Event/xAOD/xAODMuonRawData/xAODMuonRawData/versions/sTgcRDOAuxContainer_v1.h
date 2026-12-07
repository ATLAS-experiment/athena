/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_VERSIONS_STGCRDOAUXCONTAINER_V1_H
#define XAODMUONRAWDATA_VERSIONS_STGCRDOAUXCONTAINER_V1_H

#include <cstdint>
#include <vector>

#include "xAODCore/AuxContainerBase.h"

namespace xAOD {

  /// @brief Auxiliary store of the sTGC RDOs
  class sTgcRDOAuxContainer_v1 : public AuxContainerBase {
   public:
    sTgcRDOAuxContainer_v1();

   private:
    /// @name xAOD::MuonRDO_v1 variables
    /// @{
    std::vector<unsigned int> identifierHash{};
    std::vector<std::uint16_t> status{};
    /// @}
    /// @name xAOD::sTgcRDO_v1 variables
    /// @{
    std::vector<std::uint8_t> gasGap{};
    std::vector<std::uint8_t> channelType{};
    std::vector<std::uint16_t> channel{};
    std::vector<std::uint16_t> tdo{};
    std::vector<std::uint16_t> pdo{};
    std::vector<std::uint8_t> relBcId{};
    /// @}
  };

}  // namespace xAOD

#include "xAODCore/BaseInfo.h"
SG_BASE(xAOD::sTgcRDOAuxContainer_v1, xAOD::AuxContainerBase);

#endif  // XAODMUONRAWDATA_VERSIONS_STGCRDOAUXCONTAINER_V1_H
