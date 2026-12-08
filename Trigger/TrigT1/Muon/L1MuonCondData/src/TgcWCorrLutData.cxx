/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "L1MuonCondData/TgcWCorrLutData.h"

#include <ostream>

namespace {

int hexValue(char digit) {
  if (digit >= '0' && digit <= '9') return digit - '0';
  if (digit >= 'A' && digit <= 'F') return digit - 'A' + 10;
  if (digit >= 'a' && digit <= 'f') return digit - 'a' + 10;
  return -1;
}

}  // namespace

namespace L1Muon::L1TGC {

std::uint32_t TgcWCorrLutData::key() const {
  return key(isAside, module, etaId);
}

std::uint32_t TgcWCorrLutData::key(int isAside, unsigned int module,
                                   unsigned int etaId) {
  return static_cast<std::uint32_t>(isAside - s_foldedSide) << 10 |
         module << 8 | etaId;
}

std::uint32_t TgcWCorrLutData::address(unsigned int module, unsigned int etaId,
                                       unsigned int wirePos,
                                       unsigned int stripPos) {
  const std::uint32_t slr = module < s_modules ? s_slrOfModule[module] : 0;
  return ((slr & 0x3) << 24) | ((etaId & 0xFFFF) << 8) |
         ((stripPos & 0x3F) << 2) | (wirePos & 0x3);
}

StatusCode TgcWCorrLutData::decode(const std::string& wCorrHex) {
  if (wCorrHex.size() != 2 * s_positions) {
    return StatusCode::FAILURE;
  }
  for (unsigned int position = 0; position < s_positions; ++position) {
    const int high = hexValue(wCorrHex[2 * position]);
    const int low = hexValue(wCorrHex[2 * position + 1]);
    if (high < 0 || low < 0) {
      return StatusCode::FAILURE;
    }
    wCorr[position] = static_cast<std::uint8_t>(high << 4 | low);
  }
  return StatusCode::SUCCESS;
}

std::ostream& operator<<(std::ostream& ostr, const TgcWCorrLutData& obj) {
  return ostr << obj.isAside << '/' << obj.module << '/' << obj.etaId;
}

}  // namespace L1Muon::L1TGC
