/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_VERSIONS_MUONROBHEADERAUXCONTAINER_V1_H
#define XAODMUONRAWDATA_VERSIONS_MUONROBHEADERAUXCONTAINER_V1_H

#include <cstdint>
#include <vector>

#include "xAODCore/AuxContainerBase.h"

namespace xAOD {

  /// @brief Auxiliary store of the muon ROB headers
  class MuonRobHeaderAuxContainer_v1 : public AuxContainerBase {
   public:
    MuonRobHeaderAuxContainer_v1();

   private:
    std::vector<std::uint32_t> sourceId{};
    std::vector<std::int8_t> technology{};
    std::vector<std::uint32_t> l1Id{};
    std::vector<std::uint16_t> bcId{};
    std::vector<std::uint32_t> robStatus{};
    std::vector<std::uint32_t> rodStatus{};
    std::vector<std::uint32_t> nRDOs{};
    std::vector<std::uint32_t> flags{};
  };

}  // namespace xAOD

#include "xAODCore/BaseInfo.h"
SG_BASE(xAOD::MuonRobHeaderAuxContainer_v1, xAOD::AuxContainerBase);

#endif  // XAODMUONRAWDATA_VERSIONS_MUONROBHEADERAUXCONTAINER_V1_H
