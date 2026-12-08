/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MUONCONDDATA_TGCSTRIPLUT_H
#define L1MUONCONDDATA_TGCSTRIPLUT_H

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
#include "L1MuonCondData/TgcStripLutData.h"
#include "nlohmann/json_fwd.hpp"

namespace L1Muon::L1TGC {

/**
 * @brief Conditions object holding the TGC Sector Logic Strip LUT (strip
 * segment reconstruction), indexed by side and firmware RAM address
 * (TgcStripLutData).
 *
 * If the LUT is side-folded (MC), its A-side LUT (isAside -1) is used for
 * both sides as it is.
 */
class TgcStripLut : public AthMessaging {
 public:
  TgcStripLut() : AthMessaging{"TgcStripLut"} {}

  /**
   * @brief Add the entries of one payload in the JSON format of the Strip
   * LUT (LUTType "TGC Strip Coincidence"; SchemaVersion is not checked). Its
   * "strip_patterns" are nested as isAside / module / unit / subunit, each
   * holding "m1_scans": [M3, M2, M1_first, [dPhi, ...]] for the consecutive
   * M1 = M1_first + i. The table is filled with setMetadata() and insert().
   * @return FAILURE, with the reason printed as an ERROR message, if the
   * payload is malformed or conflicts with the payloads added before.
   */
  StatusCode addPayload(const nlohmann::json& payload);

  /// Set the metadata of the table; return false if it differs from the
  /// metadata set before (by another payload).
  bool setMetadata(bool sideFolded, const std::string& dataType);

  /// Store one entry; return false if its position or value is out of range
  /// (isAside must be -1 when side-folded) or its address already filled.
  bool insert(const TgcStripLutData& entry);

  /// 9-bit word (TgcStripLutData::word()) at the 24-bit firmware address on
  /// the A (@p isAside) or C side, or std::nullopt if there is no entry.
  /// The word TgcStripLutData::s_noSegment is returned as it is.
  std::optional<std::uint32_t> word(bool isAside, std::uint32_t address) const;

  std::size_t entryCount() const { return m_words.size(); }
  /// True if one table is used for both sides (MC).
  bool sideFolded() const { return m_sideFolded; }
  /// Metadata DataType of the payloads ("Data" or "MC").
  // cppcheck-suppress returnByReference; returned by value on purpose
  std::string dataType() const { return m_dataType; }

 private:
  /// Print the ERROR message for an invalid key of nesting level @p level.
  StatusCode badKey(std::string_view level, const std::string& key) const;
  /// Add the entries of one "m1_scans" item at the position of @p entry.
  StatusCode addM1Scan(const nlohmann::json& scan, TgcStripLutData& entry);

  bool m_hasMetadata{false};
  bool m_sideFolded{false};
  std::string m_dataType{};
  /// isAside and address() -> word()
  std::unordered_map<std::uint32_t, std::uint32_t> m_words{};
};

}  // namespace L1Muon::L1TGC

CLASS_DEF(L1Muon::L1TGC::TgcStripLut, 215082754, 1)
CONDCONT_DEF(L1Muon::L1TGC::TgcStripLut, 19474086);

#endif
