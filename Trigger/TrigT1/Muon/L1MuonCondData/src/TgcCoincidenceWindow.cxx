/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "L1MuonCondData/TgcCoincidenceWindow.h"

#include <charconv>
#include <string_view>
#include <system_error>

#include "nlohmann/json.hpp"

namespace {

using L1Muon::L1TGC::TgcCoincidenceWindow;
using L1Muon::L1TGC::TgcCoincidenceWindowData;

constexpr std::string_view s_lutType{"TGC Wire-Strip Coincidence"};

constexpr int s_foldedSide = TgcCoincidenceWindowData::s_foldedSide;
constexpr unsigned int s_octants = 8;
constexpr unsigned int s_modules = 9;
constexpr unsigned int s_endcapWireUnits = 37;
constexpr unsigned int s_forwardWireUnits = 16;
constexpr unsigned int s_wireSubUnits = 4;
constexpr unsigned int s_stripUnits = 4;

bool isForwardModule(unsigned int module) {
  return module % 3 == 2;
}

unsigned int wireUnits(unsigned int module) {
  return isForwardModule(module) ? s_forwardWireUnits : s_endcapWireUnits;
}

/// Metadata "hierarchy": nesting of coincidence_windows.
const nlohmann::json& expectedHierarchy() {
  static const nlohmann::json hierarchy = nlohmann::json::array(
      {"isAside", "octant", "module", "wireUnit", "stripUnit"});
  return hierarchy;
}

/// Metadata "additional_param" that the lookup relies on, as written by the
/// CW JSON converter.
const nlohmann::json& expectedGeometry() {
  static const nlohmann::json geometry{
      {"module_definition",
       {{"Endcap", {0, 1, 3, 4, 6, 7}}, {"Forward", {2, 5, 8}}}},
      {"wireUnit_range",
       {{"Endcap", {0, s_endcapWireUnits - 1}},
        {"Forward", {0, s_forwardWireUnits - 1}}}},
      {"stripUnit_range", {0, s_stripUnits - 1}},
      {"dTheta_index_range", {0, TgcCoincidenceWindow::s_dThetaBins - 1}},
      {"dPhi_index_range", {0, TgcCoincidenceWindow::s_dPhiBins - 1}}};
  return geometry;
}

/// Key of one nesting level of coincidence_windows: a decimal integer in
/// [low, high], written without sign or leading zeros, whose value is an
/// object.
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

}  // namespace

namespace L1Muon::L1TGC {

StatusCode TgcCoincidenceWindow::badKey(std::string_view level,
                                        const std::string& key) const {
  ATH_MSG_ERROR("invalid " << level << " key '" << key << "' or value");
  return StatusCode::FAILURE;
}

StatusCode TgcCoincidenceWindow::addPayload(const nlohmann::json& payload) {
  if (!payload.is_object()) {
    ATH_MSG_ERROR("payload is not a JSON object");
    return StatusCode::FAILURE;
  }
  const auto metadata = payload.find("metadata");
  const auto coincidenceWindows = payload.find("coincidence_windows");
  if (metadata == payload.end() || !metadata->is_object() ||
      coincidenceWindows == payload.end() || !coincidenceWindows->is_object()) {
    ATH_MSG_ERROR(
        "payload needs the objects 'metadata' and 'coincidence_windows'");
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
  const auto octantRange = parameters->find("octant_range");
  const nlohmann::json foldedRange = nlohmann::json::array({0, 0});
  const nlohmann::json fullRange = nlohmann::json::array({0, s_octants - 1});
  if (octantRange == parameters->end() ||
      (*octantRange != foldedRange && *octantRange != fullRange)) {
    ATH_MSG_ERROR(
        "metadata 'additional_param/octant_range' is neither [0,0] nor [0,7]");
    return StatusCode::FAILURE;
  }
  const auto dataType = metadata->find("DataType");
  if (dataType == metadata->end() || !dataType->is_string()) {
    ATH_MSG_ERROR("metadata needs the string 'DataType'");
    return StatusCode::FAILURE;
  }
  const auto thresholds = parameters->find("pt_thresholds_gev");
  if (thresholds == parameters->end() || !thresholds->is_array() ||
      thresholds->size() != s_thresholdCount) {
    ATH_MSG_ERROR("metadata 'additional_param' needs 16 'pt_thresholds_gev'");
    return StatusCode::FAILURE;
  }
  std::array<float, s_thresholdCount> thresholdsGeV{};
  for (unsigned int code = 0; code < s_thresholdCount; ++code) {
    const nlohmann::json& threshold = (*thresholds)[code];
    if (!threshold.is_number()) {
      ATH_MSG_ERROR("pt_thresholds_gev must be numbers");
      return StatusCode::FAILURE;
    }
    thresholdsGeV[code] = threshold.get<float>();
  }

  const bool octantFolded = (*octantRange == foldedRange);
  if (!setMetadata(octantFolded, dataType->get_ref<const std::string&>(),
                   thresholdsGeV)) {
    ATH_MSG_ERROR("metadata differs from the payloads added before");
    return StatusCode::FAILURE;
  }

  const int lowestSide = octantFolded ? s_foldedSide : 0;
  const int highestSide = octantFolded ? s_foldedSide : 1;
  const int highestOctant = octantFolded ? 0 : s_octants - 1;
  TgcCoincidenceWindowData entry{};
  for (const auto& side : coincidenceWindows->items()) {
    const auto sideKey =
        levelKey(side.key(), side.value(), lowestSide, highestSide);
    if (!sideKey)
      return badKey("isAside", side.key());
    for (const auto& octant : side.value().items()) {
      const auto octantKey =
          levelKey(octant.key(), octant.value(), 0, highestOctant);
      if (!octantKey)
        return badKey("octant", octant.key());
      for (const auto& module : octant.value().items()) {
        const auto moduleKey =
            levelKey(module.key(), module.value(), 0, s_modules - 1);
        if (!moduleKey)
          return badKey("module", module.key());
        for (const auto& wireUnit : module.value().items()) {
          const auto wireUnitKey = levelKey(wireUnit.key(), wireUnit.value(), 0,
                                            wireUnits(*moduleKey) - 1);
          if (!wireUnitKey)
            return badKey("wireUnit", wireUnit.key());
          for (const auto& stripUnit : wireUnit.value().items()) {
            const auto stripUnitKey = levelKey(
                stripUnit.key(), stripUnit.value(), 0, s_stripUnits - 1);
            if (!stripUnitKey) {
              return badKey("stripUnit", stripUnit.key());
            }
            entry.isAside = *sideKey;
            entry.octant = *octantKey;
            entry.module = *moduleKey;
            entry.wireUnit = *wireUnitKey;
            entry.stripUnit = *stripUnitKey;
            const nlohmann::json& fields = stripUnit.value();
            const auto ptHex = fields.find("pt_hex");
            const auto maskHex = fields.find("valid_mask_hex");
            if (ptHex == fields.end() || !ptHex->is_string() ||
                maskHex == fields.end() || !maskHex->is_string()) {
              ATH_MSG_ERROR(
                  "coincidence window "
                  << entry
                  << " needs the strings 'pt_hex' and 'valid_mask_hex'");
              return StatusCode::FAILURE;
            }
            if (entry
                    .decode(ptHex->get_ref<const std::string&>(),
                            maskHex->get_ref<const std::string&>())
                    .isFailure()) {
              ATH_MSG_ERROR("coincidence window "
                            << entry
                            << ": pt_hex or valid_mask_hex has the wrong "
                               "length, a non-hexadecimal character or a pT "
                               "code in a masked bin");
              return StatusCode::FAILURE;
            }
            if (!insert(entry)) {
              ATH_MSG_ERROR("duplicate coincidence window " << entry);
              return StatusCode::FAILURE;
            }
          }
        }
      }
    }
  }
  return StatusCode::SUCCESS;
}

std::optional<std::uint8_t> TgcCoincidenceWindow::ptCode(
    const TgcCwAddress& address) const {
  if (address.dThetaIndex >= s_dThetaBins || address.dPhiIndex >= s_dPhiBins) {
    return std::nullopt;
  }
  const std::optional<std::uint32_t> key = locationKey(address);
  if (!key) {
    return std::nullopt;
  }
  const auto coincidenceWindow = m_coincidenceWindows.find(*key);
  if (coincidenceWindow == m_coincidenceWindows.end()) {
    return std::nullopt;
  }
  const std::uint8_t code =
      coincidenceWindow
          ->second[address.dThetaIndex * s_dPhiBins + address.dPhiIndex];
  if (code == TgcCoincidenceWindowData::s_maskedBin) {
    return std::nullopt;
  }
  return code;
}

std::optional<float> TgcCoincidenceWindow::ptThresholdGeV(
    const TgcCwAddress& address) const {
  const std::optional<std::uint8_t> code = ptCode(address);
  if (!code) {
    return std::nullopt;
  }
  return m_thresholdsGeV[*code];
}

unsigned int TgcCoincidenceWindow::dThetaIndexFromFirmware(
    unsigned int dThetaField) {
  constexpr unsigned int half = s_dThetaBins / 2;
  return dThetaField < half ? half + dThetaField
                            : s_dThetaBins - 1 - dThetaField;
}

unsigned int TgcCoincidenceWindow::dPhiIndexFromFirmware(
    unsigned int dPhiField) {
  constexpr unsigned int half = s_dPhiBins / 2;
  return dPhiField < half ? half - 1 - dPhiField : dPhiField;
}

bool TgcCoincidenceWindow::setMetadata(
    bool octantFolded, const std::string& dataType,
    const std::array<float, s_thresholdCount>& thresholdsGeV) {
  if (m_hasMetadata &&
      (octantFolded != m_octantFolded || dataType != m_dataType ||
       thresholdsGeV != m_thresholdsGeV)) {
    return false;
  }
  m_hasMetadata = true;
  m_octantFolded = octantFolded;
  m_dataType = dataType;
  m_thresholdsGeV = thresholdsGeV;
  return true;
}

bool TgcCoincidenceWindow::insert(const TgcCoincidenceWindowData& entry) {
  const int lowestSide = m_octantFolded ? s_foldedSide : 0;
  const int highestSide = m_octantFolded ? s_foldedSide : 1;
  const unsigned int highestOctant = m_octantFolded ? 0 : s_octants - 1;
  if (entry.isAside < lowestSide || entry.isAside > highestSide ||
      entry.octant > highestOctant || entry.module >= s_modules ||
      entry.wireUnit >= wireUnits(entry.module) ||
      entry.stripUnit >= s_stripUnits) {
    return false;
  }
  return m_coincidenceWindows.emplace(entry.key(), entry.ptCodes).second;
}

std::optional<std::uint32_t> TgcCoincidenceWindow::locationKey(
    const TgcCwAddress& address) const {
  if (address.octant >= s_octants || address.module >= s_modules ||
      address.wireUnit >= wireUnits(address.module) ||
      address.wireSubUnit >= s_wireSubUnits ||
      address.stripUnit >= s_stripUnits) {
    return std::nullopt;
  }
  if (m_octantFolded) {
    return TgcCoincidenceWindowData::key(s_foldedSide, 0, address.module,
                                         address.wireUnit, address.stripUnit);
  }
  return TgcCoincidenceWindowData::key(address.isAside ? 1 : 0, address.octant,
                                       address.module, address.wireUnit,
                                       address.stripUnit);
}

}  // namespace L1Muon::L1TGC
