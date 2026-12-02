/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MUONCONDDATA_TGCCOINCIDENCEWINDOW_H
#define L1MUONCONDDATA_TGCCOINCIDENCEWINDOW_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

#include "AthenaBaseComps/AthMessaging.h"
#include "AthenaKernel/CLASS_DEF.h"
#include "AthenaKernel/CondCont.h"
#include "GaudiKernel/StatusCode.h"
#include "L1MuonCondData/TgcCoincidenceWindowData.h"
#include "nlohmann/json_fwd.hpp"

namespace L1Muon::L1TGC {

/**
 * @brief Position and bin of one wire-strip coincidence, in Sector Logic units.
 */
struct TgcCwAddress {
  /// A side (eta > 0) if true, C side otherwise.
  bool isAside{false};
  /// Octant 0..7: Endcap trigger sector / 6, Forward trigger sector / 3.
  unsigned int octant{0};
  /// Run-3 TGC module in the octant: Endcap 0, 1, 3, 4, 6, 7; Forward 2, 5, 8.
  unsigned int module{0};
  /// Wire unit (16 M3 wire channels): Endcap 0..36, Forward 0..15.
  unsigned int wireUnit{0};
  /// Wire sub-unit 0..3. The coincidence windows do not depend on it.
  unsigned int wireSubUnit{0};
  /// Strip unit 0..3 in the trigger sector.
  unsigned int stripUnit{0};
  /// dTheta bin 0..127, in increasing dTheta. This index has the opposite
  /// dTheta sign to the learning CSV and the firmware RAM content.
  unsigned int dThetaIndex{0};
  /// dPhi bin 0..15, in increasing dPhi.
  unsigned int dPhiIndex{0};
};

/**
 * @brief Conditions object holding the TGC Sector Logic wire-strip
 * coincidence windows, indexed by their position (TgcCoincidenceWindowData).
 *
 * If the windows are octant-folded (MC), only isAside -1 and octant 0 are
 * stored and they are used for both sides and every octant.
 */
class TgcCoincidenceWindow : public AthMessaging {
 public:
  static constexpr unsigned int s_dThetaBins =
      TgcCoincidenceWindowData::s_dThetaBins;
  static constexpr unsigned int s_dPhiBins =
      TgcCoincidenceWindowData::s_dPhiBins;
  static constexpr unsigned int s_binsPerCoincidenceWindow =
      TgcCoincidenceWindowData::s_bins;
  static constexpr unsigned int s_thresholdCount = 16;

  TgcCoincidenceWindow() : AthMessaging{"TgcCoincidenceWindow"} {}

  /**
   * @brief Add the coincidence windows of one payload in the JSON format of
   * the coincidence window LUT (LUTType "TGC Wire-Strip Coincidence", nested
   * as isAside / octant / module / wireUnit / stripUnit; SchemaVersion is not
   * checked). An octant-folded payload (additional_param/octant_range [0,0])
   * holds isAside -1 and octant 0 only. The table is filled with
   * setMetadata() and insert().
   * @return FAILURE, with the reason printed as an ERROR message, if the
   * payload is malformed or conflicts with the payloads added before.
   */
  StatusCode addPayload(const nlohmann::json& payload);

  /// Set the metadata of the table; return false if it differs from the
  /// metadata set before (by another payload).
  bool setMetadata(bool octantFolded, const std::string& dataType,
                   const std::array<float, s_thresholdCount>& thresholdsGeV);

  /// Store one coincidence window; return false if its position is out of
  /// range (isAside must be -1 and octant 0 when folded) or already filled.
  bool insert(const TgcCoincidenceWindowData& entry);

  /// pT code 0..15 of the bin, or std::nullopt if the bin is masked, there is
  /// no coincidence window at the position or the address is out of range.
  std::optional<std::uint8_t> ptCode(const TgcCwAddress& address) const;
  /// pT threshold in GeV of the bin's pT code (metadata pt_thresholds_gev).
  std::optional<float> ptThresholdGeV(const TgcCwAddress& address) const;

  /// dTheta bin index of the bin that the firmware RAM holds at this dTheta
  /// field of the RAM address. The field is 63..0 for negative and 64..127
  /// for positive firmware dTheta; the bin index has the opposite sign, so
  /// the result is 64..127 and 63..0.
  static unsigned int dThetaIndexFromFirmware(unsigned int dThetaField);
  /// dPhi bin index from the dPhi field of the firmware RAM address
  /// (7..0 for negative, 8..15 for positive dPhi).
  static unsigned int dPhiIndexFromFirmware(unsigned int dPhiField);

  std::size_t coincidenceWindowCount() const {
    return m_coincidenceWindows.size();
  }
  /// True if the coincidence windows are folded into one octant (MC).
  bool octantFolded() const { return m_octantFolded; }
  /// Metadata DataType of the payloads ("Data" or "MC").
  // cppcheck-suppress returnByReference; returned by value on purpose
  std::string dataType() const { return m_dataType; }

 private:
  using Bins = std::array<std::uint8_t, s_binsPerCoincidenceWindow>;

  std::optional<std::uint32_t> locationKey(const TgcCwAddress& address) const;
  /// Print the ERROR message for an invalid key of nesting level @p level.
  StatusCode badKey(std::string_view level, const std::string& key) const;

  bool m_hasMetadata{false};
  bool m_octantFolded{false};
  std::string m_dataType{};
  std::array<float, s_thresholdCount> m_thresholdsGeV{};
  /// TgcCoincidenceWindowData::key() -> ptCodes
  std::unordered_map<std::uint32_t, Bins> m_coincidenceWindows{};
};

}  // namespace L1Muon::L1TGC

CLASS_DEF(L1Muon::L1TGC::TgcCoincidenceWindow, 158923956, 1)
CONDCONT_DEF(L1Muon::L1TGC::TgcCoincidenceWindow, 204949930);

#endif
