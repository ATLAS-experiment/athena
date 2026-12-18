/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonCommonByteStream/RobFragmentBuilder.h"

#include <stdexcept>

#include "eformat/Status.h"
#include "eformat/write/eformat.h"

namespace MuonR4::bs {

  std::vector<uint32_t> makeRobFragment(const uint32_t sourceId, const std::span<const uint32_t> rodData, const RodHeaderInfo& info) {
    // as in FullEventAssembler::RodToRob
    eformat::write::ROBFragment rob(sourceId, info.runNumber, info.l1Id, info.bcId, info.l1TriggerType, info.detEvType,
                                    static_cast<uint32_t>(rodData.size()), rodData.data(), eformat::STATUS_BACK);
    rob.minor_version(info.robMinorVersion);
    rob.rod_minor_version(info.rodMinorVersion);

    std::vector<uint32_t> words(rob.size_word());
    const uint32_t copied = eformat::write::copy(*rob.bind(), words.data(), words.size());
    if (copied != words.size()) throw std::runtime_error("makeRobFragment: eformat serialization failed");
    return words;
  }

}  // namespace MuonR4::bs
