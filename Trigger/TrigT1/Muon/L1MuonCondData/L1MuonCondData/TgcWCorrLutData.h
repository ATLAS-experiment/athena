/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MUONCONDDATA_TGCWCORRLUTDATA_H
#define L1MUONCONDDATA_TGCWCORRLUTDATA_H

#include <array>
#include <cstdint>
#include <iosfwd>
#include <string>

#include "GaudiKernel/StatusCode.h"

namespace L1Muon::L1TGC {

/**
 * @brief WCorr LUT (wire position correction) of one eta ID: its position
 * isAside / module / etaId and the corrected wire position of each of the
 * 4 x 64 (wirePos, stripPos) pairs.
 *
 * key() packs the position into the key of TgcWCorrLut; decode() fills the
 * corrected wire positions from the "wcorr_hex" string of a payload.
 */
struct TgcWCorrLutData {
  /// isAside of a side-folded table (MC), used for both sides.
  static constexpr int s_foldedSide = -1;
  /// Modules 0, 1, 2 are SLR 0, 2 (Endcap) and 3 (Forward).
  static constexpr unsigned int s_modules = 3;
  static constexpr std::array<unsigned int, s_modules> s_slrOfModule{0, 2, 3};
  /// Eta IDs: global wire subunit 4 * wire unit + wire subunit.
  static constexpr unsigned int s_endcapEtaIds = 148;
  static constexpr unsigned int s_forwardEtaIds = 64;
  /// Pivot (M3) position of the wire segment in the wire subunit.
  static constexpr unsigned int s_wirePositions = 4;
  /// Pivot (M3) position of the strip segment, staggered channel in the
  /// chamber.
  static constexpr unsigned int s_stripPositions = 64;
  static constexpr unsigned int s_positions =
      s_wirePositions * s_stripPositions;
  /// Corrected wire position of no entry.
  static constexpr std::uint8_t s_noEntry = 0;

  int isAside{0};  ///< 1 = A side, 0 = C side, -1 = both sides (folded)
  /// Module 0, 1, 2: SLR 0, 2 (Endcap) and 3 (Forward).
  unsigned int module{0};
  unsigned int etaId{0};
  /// Corrected wire position of index(wirePos, stripPos), or s_noEntry.
  std::array<std::uint8_t, s_positions> wCorr{};

  /// 12-bit key: [isAside + 1 (2)] [module (2)] [etaId (8)]. The fields must
  /// be in range.
  std::uint32_t key() const;
  static std::uint32_t key(int isAside, unsigned int module,
                           unsigned int etaId);
  /// Index of wCorr: wirePos * 64 + stripPos.
  static unsigned int index(unsigned int wirePos, unsigned int stripPos) {
    return wirePos * s_stripPositions + stripPos;
  }
  /// 26-bit firmware address: [SLR (2)] [etaId (16)] [stripPos (6)]
  /// [wirePos (2)]. The fields must be in range.
  static std::uint32_t address(unsigned int module, unsigned int etaId,
                               unsigned int wirePos, unsigned int stripPos);

  /// Fill wCorr from wcorr_hex: two hexadecimal digits per index, the first
  /// index first.
  /// @return FAILURE if the string is malformed; the caller prints the
  /// ERROR message.
  StatusCode decode(const std::string& wCorrHex);
};

/// Position as "isAside/module/etaId".
std::ostream& operator<<(std::ostream& ostr, const TgcWCorrLutData& obj);

}  // namespace L1Muon::L1TGC

#endif
