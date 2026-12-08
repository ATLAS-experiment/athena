/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "L1MuonCondData/TgcWireLutData.h"

#include <ostream>

namespace L1Muon::L1TGC {

std::uint32_t TgcWireLutData::address() const {
  const std::uint32_t slr = module < s_modules ? s_slrOfModule[module] : 0;
  return ((slr & 0x3) << 22) | ((unit & 0x3F) << 16) | ((subunit & 0x3) << 14) |
         ((m1 & 0x3) << 12) | (((m1 >> 2) & 0x1F) << 7) | ((m2 & 0x1F) << 2) |
         (m3 & 0x3);
}

std::uint32_t TgcWireLutData::word() const {
  const bool negative = dTheta < 0;
  const auto magnitude =
      static_cast<std::uint32_t>(negative ? ~dTheta : dTheta);
  const std::uint32_t m3Position = s_m3Positions * subunit + m3;
  return (s_flag << 16) | ((m3Position & 0xF) << 12) |
         (negative ? s_dThetaSignBit : 0) | ((magnitude & 0x7F) << 4) |
         (ptThreshold & 0xF);
}

std::ostream& operator<<(std::ostream& ostr, const TgcWireLutData& obj) {
  return ostr << obj.isAside << '/' << obj.module << '/' << obj.unit << '/'
              << obj.subunit << ' ' << obj.m3 << '/' << obj.m2 << '/' << obj.m1
              << " -> " << obj.dTheta << '/' << obj.ptThreshold;
}

}  // namespace L1Muon::L1TGC
