/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "L1MuonCondData/TgcCoincidenceWindowData.h"

#include <ostream>

namespace {

int hexValue(char digit) {
  if (digit >= '0' && digit <= '9')
    return digit - '0';
  if (digit >= 'A' && digit <= 'F')
    return digit - 'A' + 10;
  if (digit >= 'a' && digit <= 'f')
    return digit - 'a' + 10;
  return -1;
}

}  // namespace

namespace L1Muon::L1TGC {

std::uint32_t TgcCoincidenceWindowData::key() const {
  return key(isAside, octant, module, wireUnit, stripUnit);
}

std::uint32_t TgcCoincidenceWindowData::key(int isAside, unsigned int octant,
                                            unsigned int module,
                                            unsigned int wireUnit,
                                            unsigned int stripUnit) {
  return static_cast<std::uint32_t>(isAside - s_foldedSide) << 15 |
         octant << 12 | module << 8 | wireUnit << 2 | stripUnit;
}

StatusCode TgcCoincidenceWindowData::decode(const std::string& ptHex,
                                            const std::string& maskHex) {
  if (ptHex.size() != s_bins || maskHex.size() != s_bins / 4) {
    return StatusCode::FAILURE;
  }
  for (unsigned int bin = 0; bin < s_bins; ++bin) {
    const int code = hexValue(ptHex[bin]);
    const int maskNibble = hexValue(maskHex[bin / 4]);
    if (code < 0 || maskNibble < 0) {
      return StatusCode::FAILURE;
    }
    const bool valid = (maskNibble >> (3 - bin % 4)) & 0x1;
    if (!valid && code != 0) {
      return StatusCode::FAILURE;
    }
    ptCodes[bin] = valid ? static_cast<std::uint8_t>(code) : s_maskedBin;
  }
  return StatusCode::SUCCESS;
}

std::ostream& operator<<(std::ostream& ostr,
                         const TgcCoincidenceWindowData& obj) {
  return ostr << obj.isAside << '/' << obj.octant << '/' << obj.module << '/'
              << obj.wireUnit << '/' << obj.stripUnit;
}

}  // namespace L1Muon::L1TGC
