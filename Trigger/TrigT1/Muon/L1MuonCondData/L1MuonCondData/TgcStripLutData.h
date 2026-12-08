/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MUONCONDDATA_TGCSTRIPLUTDATA_H
#define L1MUONCONDDATA_TGCSTRIPLUTDATA_H

#include <array>
#include <cstdint>
#include <iosfwd>

namespace L1Muon::L1TGC {

/**
 * @brief One Strip LUT entry: strip segment (M1, M2, M3 hit positions) ->
 * dPhi.
 *
 * address() and word() pack it into the firmware RAM address and word,
 * the key and value of TgcStripLut.
 */
struct TgcStripLutData {
  /// isAside of a side-folded table (MC), used for both sides.
  static constexpr int s_foldedSide = -1;
  /// Modules 0, 1, 2 are SLR 0, 2 (Endcap) and 3 (Forward).
  static constexpr unsigned int s_modules = 3;
  static constexpr std::array<unsigned int, s_modules> s_slrOfModule{0, 2, 3};
  /// Units per chamber: unit = 4 * chamber + unit in the chamber.
  static constexpr unsigned int s_unitsPerChamber = 4;
  static constexpr unsigned int s_endcapUnits = 5 * s_unitsPerChamber;
  static constexpr unsigned int s_forwardUnits = 1 * s_unitsPerChamber;
  static constexpr unsigned int s_subunits = 2;
  static constexpr unsigned int s_m3Positions = 8;
  static constexpr unsigned int s_m2Positions = 16;
  static constexpr unsigned int s_m1Positions = 32;
  /// Range of the dPhi code (9-bit sign-magnitude, see dPhi).
  static constexpr int s_minDPhi = -256;
  static constexpr int s_maxDPhi = 255;
  /// dPhi sign bit of the Strip LUT word (1 = positive).
  static constexpr std::uint32_t s_dPhiSignBit = 1u << 8;
  /// Word of no strip segment (dPhi code 255).
  static constexpr std::uint32_t s_noSegment = 0x1FF;

  int isAside{0};  ///< 1 = A side, 0 = C side, -1 = both sides (folded)
  /// Module 0, 1, 2: SLR 0, 2 (Endcap) and 3 (Forward).
  unsigned int module{0};
  /// Pivot (M3) strip unit, 4 * chamber + unit in the chamber: staggered M3
  /// channel in the chamber = 8 * (2 * (unit % 4) + subunit) + m3.
  unsigned int unit{0};
  unsigned int subunit{0};
  /// Hit positions: local channels of M1 and M2 in the unit window, M3 in
  /// the subunit.
  unsigned int m1{0};
  unsigned int m2{0};
  unsigned int m3{0};
  /// dPhi code: k for +k and ~k (= -k - 1) for -k, so that +0 and -0 stay
  /// distinct. 255 is no strip segment (word s_noSegment).
  int dPhi{0};

  /// 24-bit firmware address: [SLR (2)] [chamber (3)] [unit in chamber (2)]
  /// [subunit (1)] [0 (3)] [M2[0] (1)] [M1[1:0] (2)] [subunit (1)]
  /// [M1[4:2] (3)] [M2[3:1] (3)] [M3 (3)]. The fields must be in range.
  std::uint32_t address() const;
  /// 9-bit word: [dPhi sign, 1 = positive (1)] [|dPhi| (8)].
  std::uint32_t word() const;
};

/// Position and value as "isAside/module/unit/subunit M3/M2/M1 -> dPhi".
std::ostream& operator<<(std::ostream& ostr, const TgcStripLutData& obj);

}  // namespace L1Muon::L1TGC

#endif
