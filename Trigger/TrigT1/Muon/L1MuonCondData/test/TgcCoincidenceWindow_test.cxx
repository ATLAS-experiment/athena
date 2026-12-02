/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "L1MuonCondData/TgcCoincidenceWindow.h"

#include <array>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "nlohmann/json.hpp"

namespace {

using L1Muon::L1TGC::TgcCoincidenceWindow;
using L1Muon::L1TGC::TgcCoincidenceWindowData;
using L1Muon::L1TGC::TgcCwAddress;

constexpr unsigned int s_bins =
    TgcCoincidenceWindow::s_binsPerCoincidenceWindow;
constexpr unsigned int s_dPhiBins = TgcCoincidenceWindow::s_dPhiBins;

/// Keys of isAside, octant, module, wireUnit and stripUnit in the JSON.
using Location = std::array<std::string, 5>;

bool check(const bool condition, const std::string_view description) {
  if (!condition) {
    std::cerr << "Test failed: " << description << '\n';
  }
  return condition;
}

unsigned int expectedCode(unsigned int dThetaIndex, unsigned int dPhiIndex) {
  return (dThetaIndex + 3 * dPhiIndex) % 16;
}

Location location(int side, unsigned int octant, unsigned int module,
                  unsigned int wireUnit, unsigned int stripUnit) {
  return {std::to_string(side), std::to_string(octant), std::to_string(module),
          std::to_string(wireUnit), std::to_string(stripUnit)};
}

/// Metadata as written by the CW JSON converter (Data, or octant-folded MC).
nlohmann::json makePayload(bool octantFolded) {
  nlohmann::json thresholds = nlohmann::json::array();
  for (unsigned int code = 0; code < 16; ++code) {
    thresholds.push_back(5.0 + code);
  }
  const nlohmann::json isAsideDefinition =
      octantFolded ? nlohmann::json{{"-1", "C-side and A-side"}}
                   : nlohmann::json{{"0", "C-side"}, {"1", "A-side"}};
  return nlohmann::json{
      {"metadata",
       {{"Detector", "L1Muon"},
        {"SchemaVersion", "1.0"},
        {"LHCRunPeriod", 4},
        {"DataType", octantFolded ? "MC" : "Data"},
        {"LUTType", "TGC Wire-Strip Coincidence"},
        {"hierarchy", {"isAside", "octant", "module", "wireUnit", "stripUnit"}},
        {"additional_param",
         {{"isAside_definition", isAsideDefinition},
          {"octant_range", {0, octantFolded ? 0 : 7}},
          {"module_definition",
           {{"Endcap", {0, 1, 3, 4, 6, 7}}, {"Forward", {2, 5, 8}}}},
          {"wireUnit_range", {{"Endcap", {0, 36}}, {"Forward", {0, 15}}}},
          {"stripUnit_range", {0, 3}},
          {"dTheta_index_range", {0, 127}},
          {"dPhi_index_range", {0, 15}},
          {"pt_thresholds_gev", thresholds}}}}},
      {"coincidence_windows", nlohmann::json::object()}};
}

nlohmann::json& parameters(nlohmann::json& payload) {
  return payload["metadata"]["additional_param"];
}

nlohmann::json& entry(nlohmann::json& payload, const Location& at) {
  return payload["coincidence_windows"][at[0]][at[1]][at[2]][at[3]][at[4]];
}

/// Bins 0..3 (dTheta 0, dPhi 0..3) are masked; the others hold expectedCode.
void addCoincidenceWindow(nlohmann::json& payload, const Location& at) {
  static constexpr char hexDigits[] = "0123456789ABCDEF";
  std::string ptHex(s_bins, '0');
  std::string maskHex(s_bins / 4, 'F');
  maskHex[0] = '0';
  for (unsigned int bin = 4; bin < s_bins; ++bin) {
    ptHex[bin] = hexDigits[expectedCode(bin / s_dPhiBins, bin % s_dPhiBins)];
  }
  entry(payload, at) = {{"pt_hex", ptHex}, {"valid_mask_hex", maskHex}};
}

TgcCwAddress address(bool isAside, unsigned int octant, unsigned int module,
                     unsigned int wireUnit, unsigned int stripUnit,
                     unsigned int dThetaIndex, unsigned int dPhiIndex) {
  TgcCwAddress result{};
  result.isAside = isAside;
  result.octant = octant;
  result.module = module;
  result.wireUnit = wireUnit;
  result.stripUnit = stripUnit;
  result.dThetaIndex = dThetaIndex;
  result.dPhiIndex = dPhiIndex;
  return result;
}

bool rejects(const nlohmann::json& payload,
             const std::string_view description) {
  TgcCoincidenceWindow coincidenceWindow;
  // The error is expected: print only FATAL messages (noerror.sh).
  coincidenceWindow.setLevel(MSG::FATAL);
  const bool rejected = coincidenceWindow.addPayload(payload).isFailure();
  return check(rejected, description);
}

/// Payload with one coincidence window at @p at.
bool rejectsLocation(bool octantFolded, const Location& at,
                     const std::string_view description) {
  nlohmann::json payload = makePayload(octantFolded);
  addCoincidenceWindow(payload, at);
  return rejects(payload, description);
}

bool testFullDetector() {
  bool success = true;
  nlohmann::json payload = makePayload(false);
  addCoincidenceWindow(payload, location(1, 1, 4, 5, 2));   // Endcap A side
  addCoincidenceWindow(payload, location(0, 7, 0, 0, 1));   // Endcap C side
  addCoincidenceWindow(payload, location(1, 7, 8, 15, 3));  // Forward A side

  TgcCoincidenceWindow coincidenceWindow;
  if (!check(coincidenceWindow.addPayload(payload).isSuccess(),
             "full-detector payload")) {
    return false;
  }
  success &= check(coincidenceWindow.coincidenceWindowCount() == 3,
                   "coincidence window count");
  success &= check(!coincidenceWindow.octantFolded(), "not folded");
  success &= check(coincidenceWindow.dataType() == "Data", "DataType");

  const auto code = coincidenceWindow.ptCode(address(true, 1, 4, 5, 2, 7, 3));
  success &= check(code && *code == expectedCode(7, 3), "pT code, theta-major");
  const auto threshold =
      coincidenceWindow.ptThresholdGeV(address(true, 1, 4, 5, 2, 7, 3));
  success &= check(threshold && *threshold == 5.F + expectedCode(7, 3),
                   "pT threshold");
  for (unsigned int wireSubUnit = 0; wireSubUnit < 4; ++wireSubUnit) {
    TgcCwAddress sub = address(true, 1, 4, 5, 2, 7, 3);
    sub.wireSubUnit = wireSubUnit;
    success &=
        check(coincidenceWindow.ptCode(sub) == code, "wire sub-unit ignored");
  }
  success &= check(!coincidenceWindow.ptCode(address(true, 1, 4, 5, 2, 0, 2)),
                   "masked bin");
  success &= check(!coincidenceWindow.ptCode(address(false, 1, 4, 5, 2, 7, 3)),
                   "no coincidence window on the other side");
  success &= check(!coincidenceWindow.ptCode(address(true, 2, 4, 5, 2, 7, 3)),
                   "no coincidence window in the other octant");
  success &= check(!coincidenceWindow.ptCode(address(true, 1, 3, 5, 2, 7, 3)),
                   "no coincidence window in the other module");
  success &= check(!coincidenceWindow.ptCode(address(true, 1, 4, 5, 1, 7, 3)),
                   "no coincidence window in the other strip unit");
  success &= check(coincidenceWindow.ptCode(address(false, 7, 0, 0, 1, 64,
                                                    8)) == expectedCode(64, 8),
                   "C side coincidence window");
  success &= check(coincidenceWindow.ptCode(address(
                       true, 7, 8, 15, 3, 127, 15)) == expectedCode(127, 15),
                   "forward coincidence window");

  TgcCwAddress outside = address(true, 1, 4, 5, 2, 7, 3);
  outside.wireSubUnit = 4;
  success &= check(!coincidenceWindow.ptCode(outside), "wire sub-unit 4");
  success &= check(!coincidenceWindow.ptCode(address(true, 1, 4, 5, 2, 128, 3)),
                   "dTheta out of range");
  success &= check(!coincidenceWindow.ptCode(address(true, 1, 4, 5, 2, 7, 16)),
                   "dPhi out of range");
  success &= check(!coincidenceWindow.ptCode(address(true, 1, 4, 37, 2, 7, 3)),
                   "wire unit beyond the endcap");
  success &= check(!coincidenceWindow.ptCode(address(true, 7, 8, 16, 3, 7, 3)),
                   "wire unit beyond the forward");
  success &= check(!coincidenceWindow.ptCode(address(true, 1, 9, 5, 2, 7, 3)),
                   "module out of range");
  success &= check(!coincidenceWindow.ptCode(address(true, 1, 4, 5, 4, 7, 3)),
                   "strip unit out of range");
  // Octant 8 must not alias the C side of octant 0 in the storage key.
  addCoincidenceWindow(payload, location(0, 0, 4, 5, 2));
  TgcCoincidenceWindow withOctantZero;
  success &= check(withOctantZero.addPayload(payload).isSuccess() &&
                       !withOctantZero.ptCode(address(false, 8, 4, 5, 2, 7, 3)),
                   "octant out of range");
  return success;
}

bool testOctantFolded() {
  bool success = true;
  nlohmann::json payload = makePayload(true);
  addCoincidenceWindow(payload, location(-1, 0, 3, 3, 0));  // Endcap
  addCoincidenceWindow(payload, location(-1, 0, 5, 2, 3));  // Forward

  TgcCoincidenceWindow coincidenceWindow;
  if (!check(coincidenceWindow.addPayload(payload).isSuccess(),
             "folded payload")) {
    return false;
  }
  success &= check(coincidenceWindow.octantFolded(), "folded");
  success &= check(coincidenceWindow.dataType() == "MC", "MC DataType");
  for (unsigned int octant = 0; octant < 8; ++octant) {
    for (const bool isAside : {false, true}) {
      success &= check(
          coincidenceWindow.ptCode(address(isAside, octant, 3, 3, 0, 20, 5)) ==
              expectedCode(20, 5),
          "endcap octants and sides share the coincidence window");
      success &=
          check(coincidenceWindow.ptCode(address(isAside, octant, 5, 2, 3, 100,
                                                 12)) == expectedCode(100, 12),
                "forward octants and sides share the coincidence window");
    }
  }
  success &= check(!coincidenceWindow.ptCode(address(false, 0, 4, 3, 0, 20, 5)),
                   "no coincidence window in the other module");
  success &= check(!coincidenceWindow.ptCode(address(false, 8, 3, 3, 0, 20, 5)),
                   "octant out of range when folded");
  return success;
}

bool testChannels() {
  bool success = true;
  nlohmann::json first = makePayload(false);
  addCoincidenceWindow(first, location(1, 0, 0, 1, 0));
  nlohmann::json second = makePayload(false);
  addCoincidenceWindow(second, location(0, 0, 0, 1, 0));

  TgcCoincidenceWindow coincidenceWindow;
  success &= check(coincidenceWindow.addPayload(first).isSuccess() &&
                       coincidenceWindow.addPayload(second).isSuccess(),
                   "two channels are merged");
  success &= check(coincidenceWindow.coincidenceWindowCount() == 2,
                   "merged coincidence window count");
  // The errors below are expected: print only FATAL messages (noerror.sh).
  coincidenceWindow.setLevel(MSG::FATAL);
  success &= check(coincidenceWindow.addPayload(first).isFailure(),
                   "duplicate coincidence window");

  success &= check(coincidenceWindow.addPayload(makePayload(true)).isFailure(),
                   "channels with a different octant folding");
  nlohmann::json otherDataType = makePayload(false);
  otherDataType["metadata"]["DataType"] = "MC";
  success &= check(coincidenceWindow.addPayload(otherDataType).isFailure(),
                   "channels with a different DataType");
  nlohmann::json otherThresholds = makePayload(false);
  parameters(otherThresholds)["pt_thresholds_gev"][0] = 4.0;
  success &= check(coincidenceWindow.addPayload(otherThresholds).isFailure(),
                   "channels with different thresholds");
  return success;
}

bool testMalformedMetadata() {
  bool success = true;
  nlohmann::json payload = makePayload(false);
  payload["metadata"]["LUTType"] = "other";
  success &= rejects(payload, "other LUTType");

  payload = makePayload(false);
  payload["metadata"]["hierarchy"] = {"octant", "isAside", "module", "wireUnit",
                                      "stripUnit"};
  success &= rejects(payload, "other hierarchy");

  payload = makePayload(false);
  parameters(payload)["wireUnit_range"]["Endcap"] = {0, 35};
  success &= rejects(payload, "other wireUnit_range");

  payload = makePayload(false);
  parameters(payload)["module_definition"]["Forward"] = {2, 5};
  success &= rejects(payload, "other module_definition");

  payload = makePayload(false);
  parameters(payload)["octant_range"] = {0, 3};
  success &= rejects(payload, "other octant_range");

  payload = makePayload(false);
  payload["metadata"].erase("DataType");
  success &= rejects(payload, "no DataType");

  payload = makePayload(false);
  parameters(payload)["pt_thresholds_gev"] = std::vector<double>(15, 10.0);
  success &= rejects(payload, "15 thresholds");

  payload = makePayload(false);
  payload["metadata"].erase("additional_param");
  success &= rejects(payload, "no additional_param");

  payload = makePayload(false);
  payload["metadata"]["additional_param"] = "not an object";
  success &= rejects(payload, "additional_param is not an object");

  payload = makePayload(false);
  const nlohmann::json flat = parameters(payload);
  for (const auto& item : flat.items()) {
    payload["metadata"][item.key()] = item.value();
  }
  payload["metadata"].erase("additional_param");
  success &= rejects(payload, "flat metadata (before additional_param)");

  payload = makePayload(false);
  payload["windows"] = payload["coincidence_windows"];
  payload.erase("coincidence_windows");
  success &= rejects(payload, "old top-level key 'windows'");
  return success;
}

bool testMalformedLocation() {
  bool success = true;
  success &= rejectsLocation(false, location(-1, 0, 0, 0, 0),
                             "isAside -1 when not folded");
  success &=
      rejectsLocation(true, location(0, 0, 0, 0, 0), "isAside 0 when folded");
  success &=
      rejectsLocation(true, location(-1, 1, 0, 0, 0), "octant 1 when folded");
  success &= rejectsLocation(false, location(1, 8, 0, 0, 0), "octant 8");
  success &= rejectsLocation(false, location(1, 0, 9, 0, 0), "module 9");
  success &= rejectsLocation(false, location(1, 0, 0, 37, 0),
                             "wire unit beyond the endcap");
  success &= rejectsLocation(false, location(1, 0, 2, 16, 0),
                             "wire unit beyond the forward");
  success &= rejectsLocation(false, location(1, 0, 0, 0, 4), "strip unit 4");

  Location at = location(1, 0, 0, 0, 0);
  at[1] = "01";
  success &= rejectsLocation(false, at, "leading zero");
  at = location(1, 0, 0, 0, 0);
  at[2] = "abc";
  success &= rejectsLocation(false, at, "non-numeric key");

  nlohmann::json payload = makePayload(false);
  payload["coincidence_windows"]["1"]["0"]["0"]["0"] = "not an object";
  success &= rejects(payload, "wire unit value is not an object");
  return success;
}

bool testMalformedCoincidenceWindow() {
  bool success = true;
  const Location at = location(1, 0, 0, 0, 0);

  nlohmann::json payload = makePayload(false);
  addCoincidenceWindow(payload, at);
  entry(payload, at)["pt_codes_hex"] = entry(payload, at)["pt_hex"];
  entry(payload, at).erase("pt_hex");
  success &= rejects(payload, "old field name pt_codes_hex");

  payload = makePayload(false);
  addCoincidenceWindow(payload, at);
  entry(payload, at)["pt_hex"] = "0";
  success &= rejects(payload, "short pT string");

  payload = makePayload(false);
  addCoincidenceWindow(payload, at);
  entry(payload, at)["pt_hex"] = std::string(s_bins, 'G');
  success &= rejects(payload, "non-hexadecimal pT string");

  payload = makePayload(false);
  addCoincidenceWindow(payload, at);
  std::string ptHex = entry(payload, at)["pt_hex"].get<std::string>();
  ptHex[1] = '5';
  entry(payload, at)["pt_hex"] = ptHex;
  success &= rejects(payload, "masked bin with a pT code");
  return success;
}

bool testFirmwareFields() {
  bool success = true;
  using Cw = TgcCoincidenceWindow;
  // The firmware RAM holds CSV bin (0, 0) at address 0x03f7 (strip unit 0),
  // which the JSON stores at dTheta 127 (sign reversed).
  success &= check(Cw::dThetaIndexFromFirmware((0x03f7 >> 4) & 0x7F) == 127 &&
                       Cw::dPhiIndexFromFirmware(0x03f7 & 0xF) == 0,
                   "firmware address of CSV bin (0, 0)");
  success &= check(Cw::dThetaIndexFromFirmware(0) == 64 &&
                       Cw::dThetaIndexFromFirmware(63) == 127 &&
                       Cw::dThetaIndexFromFirmware(64) == 63 &&
                       Cw::dThetaIndexFromFirmware(127) == 0,
                   "firmware dTheta field");
  // The firmware RAM holds CSV dTheta bin c at field 63 - c (c < 64) or c;
  // the JSON holds it at 127 - c.
  bool allFields = true;
  for (unsigned int csvBin = 0; csvBin < Cw::s_dThetaBins; ++csvBin) {
    const unsigned int field = csvBin < 64 ? 63 - csvBin : csvBin;
    allFields &=
        Cw::dThetaIndexFromFirmware(field) == Cw::s_dThetaBins - 1 - csvBin;
  }
  success &= check(allFields, "every firmware dTheta field");
  success &= check(Cw::dPhiIndexFromFirmware(0) == 7 &&
                       Cw::dPhiIndexFromFirmware(8) == 8 &&
                       Cw::dPhiIndexFromFirmware(15) == 15,
                   "firmware dPhi field");
  return success;
}

TgcCoincidenceWindowData dataAt(int isAside, unsigned int octant,
                                unsigned int module, unsigned int wireUnit,
                                unsigned int stripUnit) {
  TgcCoincidenceWindowData result{};
  result.isAside = isAside;
  result.octant = octant;
  result.module = module;
  result.wireUnit = wireUnit;
  result.stripUnit = stripUnit;
  for (unsigned int bin = 0; bin < s_bins; ++bin) {
    result.ptCodes[bin] = expectedCode(bin / s_dPhiBins, bin % s_dPhiBins);
  }
  return result;
}

bool testData() {
  bool success = true;
  using Data = TgcCoincidenceWindowData;
  TgcCoincidenceWindowData entry = dataAt(1, 2, 4, 5, 2);
  std::ostringstream text;
  text << entry << ' ' << dataAt(-1, 0, 8, 15, 3);
  success &= check(text.str() == "1/2/4/5/2 -1/0/8/15/3", "position text");
  success &= check(entry.key() == Data::key(1, 2, 4, 5, 2) &&
                       Data::key(-1, 0, 0, 0, 0) == 0 &&
                       Data::key(1, 7, 8, 36, 3) ==
                           (2u << 15 | 7u << 12 | 8u << 8 | 36u << 2 | 3u),
                   "key packing");

  std::string ptHex(s_bins, '0');
  std::string maskHex(s_bins / 4, 'F');
  maskHex[0] = '7';  // bin 0 masked
  ptHex[1] = 'a';
  ptHex[s_bins - 1] = 'F';
  success &= check(entry.decode(ptHex, maskHex).isSuccess(), "decode");
  success &=
      check(entry.ptCodes[0] == Data::s_maskedBin && entry.ptCodes[1] == 10 &&
                entry.ptCodes[2] == 0 && entry.ptCodes[s_bins - 1] == 15,
            "decoded bins");
  success &= check(entry.decode(ptHex.substr(1), maskHex).isFailure(),
                   "decode rejects a short pT string");
  success &= check(entry.decode(ptHex, maskHex + "F").isFailure(),
                   "decode rejects a long mask string");
  std::string badMask = maskHex;
  badMask[3] = 'x';
  success &= check(entry.decode(ptHex, badMask).isFailure(),
                   "decode rejects a non-hexadecimal mask");
  std::string codeInMaskedBin = ptHex;
  codeInMaskedBin[0] = '1';
  success &= check(entry.decode(codeInMaskedBin, maskHex).isFailure(),
                   "decode rejects a pT code in a masked bin");
  return success;
}

bool testInsert() {
  bool success = true;
  std::array<float, TgcCoincidenceWindow::s_thresholdCount> thresholds{};
  for (unsigned int code = 0; code < thresholds.size(); ++code) {
    thresholds[code] = 5.F + code;
  }
  TgcCoincidenceWindow table;
  success &= check(table.setMetadata(false, "Data", thresholds), "metadata");
  success &= check(table.insert(dataAt(1, 2, 4, 5, 2)), "insert");
  success &=
      check(table.ptCode(address(true, 2, 4, 5, 2, 9, 4)) == expectedCode(9, 4),
            "lookup of an inserted coincidence window");
  success &= check(table.ptThresholdGeV(address(true, 2, 4, 5, 2, 9, 4)) ==
                       5.F + expectedCode(9, 4),
                   "threshold of an inserted coincidence window");
  success &= check(!table.insert(dataAt(1, 2, 4, 5, 2)), "duplicate insert");
  success &= check(!table.insert(dataAt(-1, 0, 4, 5, 2)),
                   "folded position when not folded");
  success &= check(!table.insert(dataAt(1, 8, 4, 5, 2)), "insert octant 8");
  success &= check(!table.insert(dataAt(1, 2, 2, 16, 2)),
                   "insert wire unit beyond the forward");
  success &= check(!table.insert(dataAt(1, 2, 4, 5, 4)), "insert strip unit 4");
  success &= check(table.coincidenceWindowCount() == 1, "count after inserts");
  success &= check(table.setMetadata(false, "Data", thresholds) &&
                       !table.setMetadata(true, "Data", thresholds) &&
                       !table.setMetadata(false, "MC", thresholds),
                   "metadata must not change");

  TgcCoincidenceWindow folded;
  success &= check(folded.setMetadata(true, "MC", thresholds) &&
                       folded.insert(dataAt(-1, 0, 5, 2, 3)) &&
                       !folded.insert(dataAt(1, 0, 5, 2, 3)) &&
                       !folded.insert(dataAt(-1, 1, 5, 2, 3)),
                   "folded inserts");
  success &= check(folded.ptCode(address(false, 6, 5, 2, 3, 100, 12)) ==
                       expectedCode(100, 12),
                   "lookup of a folded coincidence window");
  return success;
}

}  // namespace

int main() {
  bool success = true;
  success &= testFullDetector();
  success &= testOctantFolded();
  success &= testChannels();
  success &= testMalformedMetadata();
  success &= testMalformedLocation();
  success &= testMalformedCoincidenceWindow();
  success &= testFirmwareFields();
  success &= testData();
  success &= testInsert();
  return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
