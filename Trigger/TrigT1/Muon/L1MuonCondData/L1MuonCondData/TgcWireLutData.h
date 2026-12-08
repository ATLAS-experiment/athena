/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MUONCONDDATA_TGCWIRELUTDATA_H
#define L1MUONCONDDATA_TGCWIRELUTDATA_H

#include <array>
#include <cstdint>
#include <iosfwd>

namespace L1Muon::L1TGC {

/**
 * @brief One Wire LUT entry: wire segment (M1, M2, M3 hit positions) ->
 * dTheta and pT threshold.
 *
 * address() and word() pack it into the firmware RAM address and word,
 * the key and value of TgcWireLut.
 */
struct TgcWireLutData {
  /// isAside of a side-folded table (MC), used for both sides.
  static constexpr int s_foldedSide = -1;
  /// Modules 0, 1, 2 are SLR 0, 2 (Endcap) and 3 (Forward).
  static constexpr unsigned int s_modules = 3;
  static constexpr std::array<unsigned int, s_modules> s_slrOfModule{0, 2, 3};
  static constexpr unsigned int s_endcapUnits = 37;
  static constexpr unsigned int s_forwardUnits = 16;
  static constexpr unsigned int s_subunits = 4;
  static constexpr unsigned int s_m3Positions = 4;
  static constexpr unsigned int s_m2Positions = 32;
  static constexpr unsigned int s_m1Positions = 128;
  /// Range of the dTheta code (8-bit sign-magnitude, see dTheta).
  static constexpr int s_minDTheta = -128;
  static constexpr int s_maxDTheta = 127;
  static constexpr unsigned int s_ptThresholds = 16;
  /// Flag field of every Wire LUT word.
  static constexpr std::uint32_t s_flag = 2;
  /// dTheta sign bit of the Wire LUT word (1 = negative).
  static constexpr std::uint32_t s_dThetaSignBit = 1u << 11;

  int isAside{0};  ///< 1 = A side, 0 = C side, -1 = both sides (folded)
  /// Module 0, 1, 2: SLR 0, 2 (Endcap) and 3 (Forward).
  unsigned int module{0};
  /// Pivot (M3) wire unit: M3 channel = 16 * unit + 4 * subunit + m3.
  unsigned int unit{0};
  unsigned int subunit{0};
  /// Hit positions: local channels of M1 and M2 in the unit window, M3 in
  /// the subunit.
  unsigned int m1{0};
  unsigned int m2{0};
  unsigned int m3{0};
  /// dTheta code: k for +k and ~k (= -k - 1) for -k, so that +0 and -0
  /// stay distinct.
  int dTheta{0};
  unsigned int ptThreshold{0};

  /// 24-bit firmware address: [SLR (2)] [unit (6)] [subunit (2)]
  /// [M1[1:0] (2)] [M1[6:2] (5)] [M2 (5)] [M3 (2)]. The fields must be in
  /// range.
  std::uint32_t address() const;
  /// 18-bit word: [flag (2)] [4 * subunit + M3 (4)] [dTheta sign (1)]
  /// [|dTheta| (7)] [pT threshold (4)].
  std::uint32_t word() const;
};

/// Position and value as "isAside/module/unit/subunit M3/M2/M1 ->
/// dTheta/ptThreshold".
std::ostream& operator<<(std::ostream& ostr, const TgcWireLutData& obj);

}  // namespace L1Muon::L1TGC

#endif
