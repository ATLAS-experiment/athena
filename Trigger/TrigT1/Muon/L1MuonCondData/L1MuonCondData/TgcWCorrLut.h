/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MUONCONDDATA_TGCWCORRLUT_H
#define L1MUONCONDDATA_TGCWCORRLUT_H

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
#include "L1MuonCondData/TgcWCorrLutData.h"
#include "nlohmann/json_fwd.hpp"

namespace L1Muon::L1TGC {

/**
 * @brief Conditions object holding the TGC Sector Logic WCorr LUT (wire
 * position correction), indexed by its position (TgcWCorrLutData).
 *
 * If the LUT is side-folded (MC, ideal geometry), its tables (isAside -1)
 * are used for both sides; otherwise (Data, real chamber alignment) each side
 * has its own.
 */
class TgcWCorrLut : public AthMessaging {
 public:
  TgcWCorrLut() : AthMessaging{"TgcWCorrLut"} {}

  /**
   * @brief Add the tables of one payload in the JSON format of the WCorr LUT
   * (LUTType "TGC Wire Correction"; SchemaVersion is not checked). Its
   * "wire_corrections" are nested as isAside / module / etaId, each holding
   * the string "wcorr_hex" (TgcWCorrLutData::decode()). The table is filled
   * with setMetadata() and insert().
   * @return FAILURE, with the reason printed as an ERROR message, if the
   * payload is malformed or conflicts with the payloads added before.
   */
  StatusCode addPayload(const nlohmann::json& payload);

  /// Set the metadata of the table; return false if it differs from the
  /// metadata set before (by another payload).
  bool setMetadata(bool sideFolded, const std::string& dataType);

  /// Store the table of one eta ID; return false if its position is out of
  /// range (isAside must be -1 when side-folded) or already filled.
  bool insert(const TgcWCorrLutData& table);

  /// Corrected wire position at the 26-bit firmware address
  /// (TgcWCorrLutData::address()) on the A (@p isAside) or C side, or
  /// std::nullopt if there is no entry.
  std::optional<std::uint8_t> wCorr(bool isAside, std::uint32_t address) const;

  /// Number of eta ID tables.
  std::size_t tableCount() const { return m_tables.size(); }
  /// Number of entries (corrected wire positions other than no entry).
  std::size_t entryCount() const { return m_entryCount; }
  /// True if one table is used for both sides (MC).
  bool sideFolded() const { return m_sideFolded; }
  /// Metadata DataType of the payloads ("Data" or "MC").
  // cppcheck-suppress returnByReference; returned by value on purpose
  std::string dataType() const { return m_dataType; }

 private:
  using WCorr = std::array<std::uint8_t, TgcWCorrLutData::s_positions>;

  /// Print the ERROR message for an invalid key of nesting level @p level.
  StatusCode badKey(std::string_view level, const std::string& key) const;

  bool m_hasMetadata{false};
  bool m_sideFolded{false};
  std::string m_dataType{};
  /// TgcWCorrLutData::key() -> wCorr
  std::unordered_map<std::uint32_t, WCorr> m_tables{};
  std::size_t m_entryCount{0};
};

}  // namespace L1Muon::L1TGC

CLASS_DEF(L1Muon::L1TGC::TgcWCorrLut, 76170023, 1)
CONDCONT_DEF(L1Muon::L1TGC::TgcWCorrLut, 12860953);

#endif
