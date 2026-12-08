/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "L1MuonCondData/TgcStripLut.h"

#include <charconv>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

#include "nlohmann/json.hpp"

namespace {

using L1Muon::L1TGC::TgcStripLutData;

constexpr int s_foldedSide = TgcStripLutData::s_foldedSide;
constexpr unsigned int s_modules = TgcStripLutData::s_modules;

constexpr std::string_view s_lutType{"TGC Strip Coincidence"};
const std::string s_tablesKey{"strip_patterns"};

constexpr std::uint32_t s_addressMask = 0xFFFFFF;  // 24 bits

unsigned int units(unsigned int module) {
  return module == s_modules - 1 ? TgcStripLutData::s_forwardUnits
                                 : TgcStripLutData::s_endcapUnits;
}

/// Key of the LUT: [isAside + 1 (2)] [firmware address (24)].
std::uint32_t lutKey(int isAside, std::uint32_t address) {
  const auto storedSide = static_cast<std::uint32_t>(isAside - s_foldedSide);
  return (storedSide << 24) | address;
}

/// Metadata "hierarchy": nesting of strip_patterns.
const nlohmann::json& expectedHierarchy() {
  static const nlohmann::json hierarchy =
      nlohmann::json::array({"isAside", "module", "unit", "subunit"});
  return hierarchy;
}

/// Metadata "additional_param" that the lookup relies on.
const nlohmann::json& expectedGeometry() {
  using Data = TgcStripLutData;
  static const nlohmann::json geometry{
      {"module_definition", {{"Endcap", {0, 1}}, {"Forward", {2}}}},
      {"module_slr",
       {Data::s_slrOfModule[0], Data::s_slrOfModule[1],
        Data::s_slrOfModule[2]}},
      {"unit_range",
       {{"Endcap", {0, Data::s_endcapUnits - 1}},
        {"Forward", {0, Data::s_forwardUnits - 1}}}},
      {"subunit_range", {0, Data::s_subunits - 1}},
      {"M3_range", {0, Data::s_m3Positions - 1}},
      {"M2_range", {0, Data::s_m2Positions - 1}},
      {"M1_range", {0, Data::s_m1Positions - 1}},
      {"m1_scan_definition", {"M3", "M2", "M1_first", "dPhi"}}};
  return geometry;
}

/// Key of one nesting level of the tables: a decimal integer in [low, high],
/// written without sign or leading zeros, whose value is an object.
std::optional<int> levelKey(const std::string& key, const nlohmann::json& value,
                            int low, int high) {
  int result = 0;
  const char* const keyEnd = key.data() + key.size();
  const auto [parsedEnd, status] = std::from_chars(key.data(), keyEnd, result);
  if (!value.is_object() || status != std::errc{} || parsedEnd != keyEnd ||
      result < low || result > high || std::to_string(result) != key) {
    return std::nullopt;
  }
  return result;
}

/// Metadata "additional_param/isAside_definition": the key "-1" if the LUT is
/// side-folded, the keys "0" and "1" otherwise.
std::optional<bool> isFoldedDefinition(const nlohmann::json& definition) {
  if (!definition.is_object()) {
    return std::nullopt;
  }
  if (definition.size() == 1 && definition.contains("-1")) {
    return true;
  }
  if (definition.size() == 2 && definition.contains("0") &&
      definition.contains("1")) {
    return false;
  }
  return std::nullopt;
}

/// Integer JSON value in [low, high].
std::optional<int> integer(const nlohmann::json& value, int low, int high) {
  if (!value.is_number_integer()) {
    return std::nullopt;
  }
  // Compare unsigned values as unsigned: above INT64_MAX they wrap if signed.
  if (value.is_number_unsigned()) {
    const auto result = value.get<std::uint64_t>();
    if (high < 0 || result > static_cast<std::uint64_t>(high) ||
        static_cast<std::int64_t>(result) < low) {
      return std::nullopt;
    }
    return static_cast<int>(result);
  }
  const auto result = value.get<std::int64_t>();
  if (result < low || result > high) {
    return std::nullopt;
  }
  return static_cast<int>(result);
}

}  // namespace

namespace L1Muon::L1TGC {

StatusCode TgcStripLut::addPayload(const nlohmann::json& payload) {
  if (!payload.is_object()) {
    ATH_MSG_ERROR("payload is not a JSON object");
    return StatusCode::FAILURE;
  }
  const auto metadata = payload.find("metadata");
  const auto patterns = payload.find(s_tablesKey);
  if (metadata == payload.end() || !metadata->is_object() ||
      patterns == payload.end() || !patterns->is_object()) {
    ATH_MSG_ERROR("payload needs the objects 'metadata' and 'strip_patterns'");
    return StatusCode::FAILURE;
  }

  const auto lutType = metadata->find("LUTType");
  if (lutType == metadata->end() || !lutType->is_string() ||
      lutType->get_ref<const std::string&>() != s_lutType) {
    ATH_MSG_ERROR("unsupported LUTType");
    return StatusCode::FAILURE;
  }
  const auto hierarchy = metadata->find("hierarchy");
  if (hierarchy == metadata->end() || *hierarchy != expectedHierarchy()) {
    ATH_MSG_ERROR("metadata 'hierarchy' is not " << expectedHierarchy().dump());
    return StatusCode::FAILURE;
  }
  const auto parameters = metadata->find("additional_param");
  if (parameters == metadata->end() || !parameters->is_object()) {
    ATH_MSG_ERROR("metadata needs the object 'additional_param'");
    return StatusCode::FAILURE;
  }
  for (const auto& item : expectedGeometry().items()) {
    const auto value = parameters->find(item.key());
    if (value == parameters->end() || *value != item.value()) {
      ATH_MSG_ERROR("metadata 'additional_param/" << item.key() << "' is not "
                                                  << item.value().dump());
      return StatusCode::FAILURE;
    }
  }
  const auto definition = parameters->find("isAside_definition");
  const std::optional<bool> folded = definition == parameters->end()
                                         ? std::nullopt
                                         : isFoldedDefinition(*definition);
  if (!folded) {
    ATH_MSG_ERROR(
        "metadata 'additional_param/isAside_definition' needs the key \"-1\" "
        "(side-folded) or the keys \"0\" and \"1\"");
    return StatusCode::FAILURE;
  }
  const auto dataType = metadata->find("DataType");
  if (dataType == metadata->end() || !dataType->is_string()) {
    ATH_MSG_ERROR("metadata needs the string 'DataType'");
    return StatusCode::FAILURE;
  }
  if (!setMetadata(*folded, dataType->get_ref<const std::string&>())) {
    ATH_MSG_ERROR("metadata differs from the payloads added before");
    return StatusCode::FAILURE;
  }

  const int lowestSide = m_sideFolded ? s_foldedSide : 0;
  const int highestSide = m_sideFolded ? s_foldedSide : 1;

  TgcStripLutData entry{};
  for (const auto& side : patterns->items()) {
    const auto sideKey =
        levelKey(side.key(), side.value(), lowestSide, highestSide);
    if (!sideKey) {
      return badKey("isAside", side.key());
    }
    for (const auto& module : side.value().items()) {
      const auto moduleKey =
          levelKey(module.key(), module.value(), 0, s_modules - 1);
      if (!moduleKey) {
        return badKey("module", module.key());
      }
      for (const auto& unit : module.value().items()) {
        const auto unitKey =
            levelKey(unit.key(), unit.value(), 0, units(*moduleKey) - 1);
        if (!unitKey) {
          return badKey("unit", unit.key());
        }
        for (const auto& subunit : unit.value().items()) {
          const auto subunitKey = levelKey(subunit.key(), subunit.value(), 0,
                                           TgcStripLutData::s_subunits - 1);
          if (!subunitKey) {
            return badKey("subunit", subunit.key());
          }
          entry.isAside = *sideKey;
          entry.module = *moduleKey;
          entry.unit = *unitKey;
          entry.subunit = *subunitKey;
          const nlohmann::json& fields = subunit.value();
          const auto scans = fields.find("m1_scans");
          if (scans == fields.end() || !scans->is_array()) {
            ATH_MSG_ERROR("Strip LUT subunit "
                          << entry << " needs the array 'm1_scans'");
            return StatusCode::FAILURE;
          }
          for (const nlohmann::json& scan : *scans) {
            if (addM1Scan(scan, entry).isFailure()) {
              return StatusCode::FAILURE;
            }
          }
        }
      }
    }
  }
  return StatusCode::SUCCESS;
}

StatusCode TgcStripLut::addM1Scan(const nlohmann::json& scan,
                                  TgcStripLutData& entry) {
  using Data = TgcStripLutData;
  const bool validScan =
      scan.is_array() && scan.size() == 4 && scan[3].is_array();
  const auto m3 =
      validScan ? integer(scan[0], 0, Data::s_m3Positions - 1) : std::nullopt;
  const auto m2 =
      validScan ? integer(scan[1], 0, Data::s_m2Positions - 1) : std::nullopt;
  const auto m1First =
      validScan ? integer(scan[2], 0, Data::s_m1Positions - 1) : std::nullopt;
  if (!m3 || !m2 || !m1First ||
      *m1First + scan[3].size() > Data::s_m1Positions) {
    ATH_MSG_ERROR("Strip LUT subunit "
                  << entry << ": invalid m1_scans item " << scan.dump()
                  << ", expected [M3, M2, M1_first, [dPhi, ...]] with M1 in "
                     "range");
    return StatusCode::FAILURE;
  }
  entry.m3 = *m3;
  entry.m2 = *m2;
  for (std::size_t i = 0; i < scan[3].size(); ++i) {
    entry.m1 = static_cast<unsigned int>(*m1First + i);
    const auto dPhi = integer(scan[3][i], Data::s_minDPhi, Data::s_maxDPhi);
    if (!dPhi) {
      ATH_MSG_ERROR("Strip LUT entry " << entry << ": dPhi "
                                       << scan[3][i].dump() << " out of range");
      return StatusCode::FAILURE;
    }
    entry.dPhi = *dPhi;
    if (!insert(entry)) {
      ATH_MSG_ERROR("duplicate Strip LUT entry " << entry);
      return StatusCode::FAILURE;
    }
  }
  return StatusCode::SUCCESS;
}

bool TgcStripLut::insert(const TgcStripLutData& entry) {
  using Data = TgcStripLutData;
  const int lowestSide = m_sideFolded ? s_foldedSide : 0;
  const int highestSide = m_sideFolded ? s_foldedSide : 1;
  if (entry.isAside < lowestSide || entry.isAside > highestSide ||
      entry.module >= s_modules || entry.unit >= units(entry.module) ||
      entry.subunit >= Data::s_subunits || entry.m3 >= Data::s_m3Positions ||
      entry.m2 >= Data::s_m2Positions || entry.m1 >= Data::s_m1Positions ||
      entry.dPhi < Data::s_minDPhi || entry.dPhi > Data::s_maxDPhi) {
    return false;
  }
  return m_words.emplace(lutKey(entry.isAside, entry.address()), entry.word())
      .second;
}

std::optional<std::uint32_t> TgcStripLut::word(bool isAside,
                                               std::uint32_t address) const {
  if (address > s_addressMask) {
    return std::nullopt;
  }
  const int side = m_sideFolded ? s_foldedSide : (isAside ? 1 : 0);
  const auto found = m_words.find(lutKey(side, address));
  if (found == m_words.end()) {
    return std::nullopt;
  }
  return found->second;
}

StatusCode TgcStripLut::badKey(std::string_view level,
                               const std::string& key) const {
  ATH_MSG_ERROR("invalid " << level << " key '" << key << "' or value");
  return StatusCode::FAILURE;
}

bool TgcStripLut::setMetadata(bool sideFolded, const std::string& dataType) {
  if (m_hasMetadata && (sideFolded != m_sideFolded || dataType != m_dataType)) {
    return false;
  }
  m_hasMetadata = true;
  m_sideFolded = sideFolded;
  m_dataType = dataType;
  return true;
}

}  // namespace L1Muon::L1TGC
