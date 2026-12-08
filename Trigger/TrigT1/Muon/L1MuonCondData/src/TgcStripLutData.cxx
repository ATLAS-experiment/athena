/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "L1MuonCondData/TgcStripLutData.h"

#include <ostream>

namespace L1Muon::L1TGC {

std::uint32_t TgcStripLutData::address() const {
  const std::uint32_t slr = module < s_modules ? s_slrOfModule[module] : 0;
  const std::uint32_t chamber = unit / s_unitsPerChamber;
  const std::uint32_t unitInChamber = unit % s_unitsPerChamber;
  const std::uint32_t pattern =
      ((m2 & 0x1) << 12) | ((m1 & 0x3) << 10) | ((subunit & 0x1) << 9) |
      (((m1 >> 2) & 0x7) << 6) | (((m2 >> 1) & 0x7) << 3) | (m3 & 0x7);
  return ((slr & 0x3) << 22) | ((chamber & 0x7) << 19) |
         ((unitInChamber & 0x3) << 17) | ((subunit & 0x1) << 16) |
         (pattern & 0xFFFF);
}

std::uint32_t TgcStripLutData::word() const {
  const bool negative = dPhi < 0;
  const auto magnitude = static_cast<std::uint32_t>(negative ? ~dPhi : dPhi);
  return (negative ? 0 : s_dPhiSignBit) | (magnitude & 0xFF);
}

std::ostream& operator<<(std::ostream& ostr, const TgcStripLutData& obj) {
  return ostr << obj.isAside << '/' << obj.module << '/' << obj.unit << '/'
              << obj.subunit << ' ' << obj.m3 << '/' << obj.m2 << '/' << obj.m1
              << " -> " << obj.dPhi;
}

}  // namespace L1Muon::L1TGC
