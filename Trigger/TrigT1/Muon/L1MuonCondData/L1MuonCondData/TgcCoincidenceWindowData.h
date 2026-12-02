/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MUONCONDDATA_TGCCOINCIDENCEWINDOWDATA_H
#define L1MUONCONDDATA_TGCCOINCIDENCEWINDOWDATA_H

#include <array>
#include <cstdint>
#include <iosfwd>
#include <string>

#include "GaudiKernel/StatusCode.h"

namespace L1Muon::L1TGC {

/**
 * @brief One coincidence window: its position isAside / octant / module /
 * wireUnit / stripUnit and the pT code of each of the 128 x 16 (dTheta, dPhi)
 * bins.
 *
 * key() packs the position into the key of TgcCoincidenceWindow; decode()
 * fills the bins from the "pt_hex" and "valid_mask_hex" strings of a
 * payload.
 */
struct TgcCoincidenceWindowData {
  static constexpr unsigned int s_dThetaBins = 128;
  static constexpr unsigned int s_dPhiBins = 16;
  static constexpr unsigned int s_bins = s_dThetaBins * s_dPhiBins;
  /// Value of a bin outside the window (valid flag 0).
  static constexpr std::uint8_t s_maskedBin = 0xFF;
  /// isAside of an octant-folded window (MC), used for both sides.
  static constexpr int s_foldedSide = -1;

  int isAside{0};  ///< 1 = A side, 0 = C side, -1 = both sides (folded)
  unsigned int octant{0};
  unsigned int module{0};
  unsigned int wireUnit{0};
  unsigned int stripUnit{0};
  /// pT code 0..15 of bin dThetaIndex * 16 + dPhiIndex, or s_maskedBin.
  std::array<std::uint8_t, s_bins> ptCodes{};

  /// 17-bit key: [isAside + 1 (2)] [octant (3)] [module (4)] [wireUnit (6)]
  /// [stripUnit (2)]. The fields must be in range.
  std::uint32_t key() const;
  static std::uint32_t key(int isAside, unsigned int octant,
                           unsigned int module, unsigned int wireUnit,
                           unsigned int stripUnit);

  /// Fill ptCodes from pt_hex (one hex digit per bin) and valid_mask_hex (one
  /// bit per bin, the first bin in the highest bit of each digit).
  /// @return FAILURE if the strings are malformed; the caller prints the
  /// ERROR message.
  StatusCode decode(const std::string& ptHex, const std::string& maskHex);
};

/// Position as "isAside/octant/module/wireUnit/stripUnit".
std::ostream& operator<<(std::ostream& ostr,
                         const TgcCoincidenceWindowData& obj);

}  // namespace L1Muon::L1TGC

#endif
