/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef L1MUONBARREL_SECTORLOGICWORDENCODER_H
#define L1MUONBARREL_SECTORLOGICWORDENCODER_H

#include <cstdint>

#include "xAODTrigL1Muon/L1RPCCandData.h"

namespace L1Muon::L1RPC {

/** @brief MuCTPI candidate words produced from one RPC candidate. */
struct SectorLogicWords {
  std::uint32_t candWord{};
  std::uint32_t candExtraWord{};
};

/** @brief Encode the RPC-owned fields of the Run-4 Sector Logic format. */
class SectorLogicWordEncoder final {
 public:
  /** @brief Encode one RPC candidate without MDT information. */
  static SectorLogicWords encode(const xAOD::L1RPCCandData& candidate);
};

}  // namespace L1Muon::L1RPC

#endif  // L1MUONBARREL_SECTORLOGICWORDENCODER_H
