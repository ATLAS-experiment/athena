/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_VERSIONS_MMRDOAUXCONTAINER_V1_H
#define XAODMUONRAWDATA_VERSIONS_MMRDOAUXCONTAINER_V1_H

#include <cstdint>
#include <vector>

#include "xAODCore/AuxContainerBase.h"

namespace xAOD {

  /// @brief Auxiliary store of the MM RDOs
  class MmRDOAuxContainer_v1 : public AuxContainerBase {
   public:
    MmRDOAuxContainer_v1();

   private:
    /// @name xAOD::MuonRDO_v1 variables
    /// @{
    std::vector<unsigned int> identifierHash{};
    std::vector<std::uint16_t> status{};
    /// @}
    /// @name xAOD::MmRDO_v1 variables
    /// @{
    std::vector<std::uint8_t> gasGap{};
    std::vector<std::uint16_t> channel{};
    std::vector<std::uint16_t> tdo{};
    std::vector<std::uint16_t> pdo{};
    std::vector<std::uint8_t> relBcId{};
    /// @}
  };

}  // namespace xAOD

#include "xAODCore/BaseInfo.h"
SG_BASE(xAOD::MmRDOAuxContainer_v1, xAOD::AuxContainerBase);

#endif  // XAODMUONRAWDATA_VERSIONS_MMRDOAUXCONTAINER_V1_H
