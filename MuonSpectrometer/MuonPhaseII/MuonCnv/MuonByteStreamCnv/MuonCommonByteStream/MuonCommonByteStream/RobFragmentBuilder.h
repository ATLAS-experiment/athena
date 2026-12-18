/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_ROBFRAGMENTBUILDER_H
#define MUONCOMMONBYTESTREAM_ROBFRAGMENTBUILDER_H

#include <cstdint>
#include <span>
#include <vector>

namespace MuonR4::bs {

  /// @brief Header information of a ROB/ROD fragment, normally taken from the event
  struct RodHeaderInfo {
    uint32_t runNumber{0};
    uint32_t l1Id{0};
    uint32_t bcId{0};
    uint32_t l1TriggerType{0};
    uint32_t detEvType{0};
    uint16_t rodMinorVersion{0};
    uint16_t robMinorVersion{0};
  };

  /**
   * @brief Wrap ROD data in a serialized ROB fragment, for standalone use and tests
   *
   * Builds the fragment as the Athena FullEventAssembler does (eformat::write::ROBFragment,
   * ROD status block after the data, default status words), with the same source id for the
   * ROB and the ROD. Inside Athena the event assembler is used instead.
   *
   * @return the full ROB fragment, readable with eformat::read::ROBFragment(words.data())
   */
  std::vector<uint32_t> makeRobFragment(uint32_t sourceId, std::span<const uint32_t> rodData, const RodHeaderInfo& info = {});

}  // namespace MuonR4::bs

#endif  // MUONCOMMONBYTESTREAM_ROBFRAGMENTBUILDER_H
