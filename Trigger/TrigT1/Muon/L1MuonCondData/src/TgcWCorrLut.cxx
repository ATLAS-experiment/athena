/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "L1MuonCondData/TgcWCorrLut.h"

#include <algorithm>
#include <charconv>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

#include "nlohmann/json.hpp"

namespace {

using L1Muon::L1TGC::TgcWCorrLutData;

constexpr int s_foldedSide = TgcWCorrLutData::s_foldedSide;
constexpr unsigned int s_modules = TgcWCorrLutData::s_modules;

constexpr std::string_view s_lutType{"TGC Wire Correction"};
const std::string s_tablesKey{"wire_corrections"};

constexpr std::uint32_t s_addressMask = 0x3FFFFFF;  // 26 bits

unsigned int etaIds(unsigned int module) {
  return module == s_modules - 1 ? TgcWCorrLutData::s_forwardEtaIds
                                 : TgcWCorrLutData::s_endcapEtaIds;
}

/// Metadata "hierarchy": nesting of wire_corrections.
const nlohmann::json& expectedHierarchy() {
  static const nlohmann::json hierarchy =
      nlohmann::json::array({"isAside", "module", "etaId"});
  return hierarchy;
}

/// Metadata "additional_param" that the lookup relies on.
const nlohmann::json& expectedGeometry() {
  using Data = TgcWCorrLutData;
  static const nlohmann::json geometry{
      {"module_definition", {{"Endcap", {0, 1}}, {"Forward", {2}}}},
      {"module_slr",
       {Data::s_slrOfModule[0], Data::s_slrOfModule[1],
        Data::s_slrOfModule[2]}},
      {"etaId_range",
       {{"Endcap", {0, Data::s_endcapEtaIds - 1}},
        {"Forward", {0, Data::s_forwardEtaIds - 1}}}},
      {"wirePos_range", {0, Data::s_wirePositions - 1}},
      {"stripPos_range", {0, Data::s_stripPositions - 1}}};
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

/// Module of the SLR in the firmware address, std::nullopt for SLR 1.
std::optional<unsigned int> moduleOfSlr(unsigned int slr) {
  for (unsigned int module = 0; module < s_modules; ++module) {
    if (TgcWCorrLutData::s_slrOfModule[module] == slr) {
      return module;
    }
  }
  return std::nullopt;
}

}  // namespace

namespace L1Muon::L1TGC {

StatusCode TgcWCorrLut::addPayload(const nlohmann::json& payload) {
  if (!payload.is_object()) {
    ATH_MSG_ERROR("payload is not a JSON object");
    return StatusCode::FAILURE;
  }
  const auto metadata = payload.find("metadata");
  const auto corrections = payload.find(s_tablesKey);
  if (metadata == payload.end() || !metadata->is_object() ||
      corrections == payload.end() || !corrections->is_object()) {
    ATH_MSG_ERROR(
        "payload needs the objects 'metadata' and 'wire_corrections'");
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

  TgcWCorrLutData table{};
  for (const auto& side : corrections->items()) {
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
      for (const auto& etaId : module.value().items()) {
        const auto etaIdKey =
            levelKey(etaId.key(), etaId.value(), 0, etaIds(*moduleKey) - 1);
        if (!etaIdKey) {
          return badKey("etaId", etaId.key());
        }
        table.isAside = *sideKey;
        table.module = *moduleKey;
        table.etaId = *etaIdKey;
        const nlohmann::json& fields = etaId.value();
        const auto wCorrHex = fields.find("wcorr_hex");
        if (wCorrHex == fields.end() || !wCorrHex->is_string()) {
          ATH_MSG_ERROR("WCorr LUT table " << table
                                           << " needs the string 'wcorr_hex'");
          return StatusCode::FAILURE;
        }
        if (table.decode(wCorrHex->get_ref<const std::string&>()).isFailure()) {
          ATH_MSG_ERROR("WCorr LUT table "
                        << table
                        << ": wcorr_hex has the wrong length or a "
                           "non-hexadecimal character");
          return StatusCode::FAILURE;
        }
        if (!insert(table)) {
          ATH_MSG_ERROR("duplicate WCorr LUT table " << table);
          return StatusCode::FAILURE;
        }
      }
    }
  }
  return StatusCode::SUCCESS;
}

bool TgcWCorrLut::insert(const TgcWCorrLutData& table) {
  const int lowestSide = m_sideFolded ? s_foldedSide : 0;
  const int highestSide = m_sideFolded ? s_foldedSide : 1;
  if (table.isAside < lowestSide || table.isAside > highestSide ||
      table.module >= s_modules || table.etaId >= etaIds(table.module)) {
    return false;
  }
  if (!m_tables.emplace(table.key(), table.wCorr).second) {
    return false;
  }
  m_entryCount +=
      table.wCorr.size() - std::count(table.wCorr.begin(), table.wCorr.end(),
                                      TgcWCorrLutData::s_noEntry);
  return true;
}

std::optional<std::uint8_t> TgcWCorrLut::wCorr(bool isAside,
                                               std::uint32_t address) const {
  if (address > s_addressMask) {
    return std::nullopt;
  }
  const std::optional<unsigned int> module = moduleOfSlr(address >> 24);
  const unsigned int etaId = (address >> 8) & 0xFFFF;
  if (!module || etaId >= etaIds(*module)) {
    return std::nullopt;
  }
  const int side = m_sideFolded ? s_foldedSide : (isAside ? 1 : 0);
  const auto table = m_tables.find(TgcWCorrLutData::key(side, *module, etaId));
  if (table == m_tables.end()) {
    return std::nullopt;
  }
  const std::uint8_t value = table->second[TgcWCorrLutData::index(
      address & 0x3, (address >> 2) & 0x3F)];
  if (value == TgcWCorrLutData::s_noEntry) {
    return std::nullopt;
  }
  return value;
}

StatusCode TgcWCorrLut::badKey(std::string_view level,
                               const std::string& key) const {
  ATH_MSG_ERROR("invalid " << level << " key '" << key << "' or value");
  return StatusCode::FAILURE;
}

bool TgcWCorrLut::setMetadata(bool sideFolded, const std::string& dataType) {
  if (m_hasMetadata && (sideFolded != m_sideFolded || dataType != m_dataType)) {
    return false;
  }
  m_hasMetadata = true;
  m_sideFolded = sideFolded;
  m_dataType = dataType;
  return true;
}

}  // namespace L1Muon::L1TGC
