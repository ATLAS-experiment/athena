/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/**
 * Regression test of the TGC Sector Logic LUTs used before the wire-strip
 * coincidence: TgcWireLut, TgcStripLut and TgcWCorrLut.
 *
 * For a few entries of each LUT (typical values, fields at their maximum,
 * +0 and -0), the firmware address and word must stay as listed below, and
 * the same values must be found after reading the entries from a JSON payload:
 * - MC (isAside -1): one table for both sides; the Wire LUT has the dTheta
 *   sign flipped on the C side,
 * - Data (isAside 1 / 0): one table per side.
 * A payload of another LUTType must be rejected.
 */

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

#include "L1MuonCondData/TgcStripLut.h"
#include "L1MuonCondData/TgcWCorrLut.h"
#include "L1MuonCondData/TgcWireLut.h"
#include "nlohmann/json.hpp"

namespace {

using L1Muon::L1TGC::TgcStripLut;
using L1Muon::L1TGC::TgcStripLutData;
using L1Muon::L1TGC::TgcWCorrLut;
using L1Muon::L1TGC::TgcWCorrLutData;
using L1Muon::L1TGC::TgcWireLut;
using L1Muon::L1TGC::TgcWireLutData;
using nlohmann::json;

bool check(const bool condition, const std::string_view description) {
  if (!condition) {
    std::cerr << "Test failed: " << description << '\n';
  }
  return condition;
}

/// Payload without entries in the JSON format of the LUTs, MC (side-folded)
/// or Data (one table per side).
json makePayload(bool sideFolded, std::string_view lutType,
                 const json& hierarchy, json parameters,
                 const std::string& tablesKey) {
  parameters["isAside_definition"] =
      sideFolded ? json{{"-1", "C-side and A-side"}}
                 : json{{"0", "C-side"}, {"1", "A-side"}};
  parameters["module_definition"] = {{"Endcap", {0, 1}}, {"Forward", {2}}};
  parameters["module_slr"] = {0, 2, 3};
  return json{{"metadata",
               {{"Detector", "L1Muon"},
                {"SchemaVersion", "1.0"},
                {"LHCRunPeriod", 4},
                {"DataType", sideFolded ? "MC" : "Data"},
                {"LUTType", lutType},
                {"hierarchy", hierarchy},
                {"additional_param", parameters}}},
              {tablesKey, json::object()}};
}

/// A payload of another LUTType must be rejected.
template <class Lut>
bool rejectsOtherLutType(json payload, const std::string& lutName) {
  payload["metadata"]["LUTType"] = "other";
  Lut lut;
  // The error is expected: print only FATAL messages (noerror.sh).
  lut.setLevel(MSG::FATAL);
  return check(lut.addPayload(payload).isFailure(),
               lutName + ": other LUTType rejected");
}

/// Append one entry to the m1_scans of a subunit: to the last item if it
/// has the same M3 and M2 and ends at the previous M1, else as a new item.
void addToM1Scans(json& scans, unsigned int m3, unsigned int m2,
                  unsigned int m1, const json& values) {
  if (!scans.empty()) {
    json& last = scans.back();
    if (last[0] == m3 && last[1] == m2 &&
        last[2].get<unsigned int>() + last[3].size() == m1) {
      for (std::size_t i = 0; i < values.size(); ++i) {
        last[3 + i].push_back(values[i]);
      }
      return;
    }
  }
  json item = json::array({m3, m2, m1});
  for (const json& value : values) {
    item.push_back(json::array({value}));
  }
  scans.push_back(item);
}

// ---------------------------------------------------------------- Wire LUT

/// One Wire LUT entry with its firmware address and (A-side) word.
/// dTheta is the JSON code: k for +k and ~k = -k - 1 for -k.
struct WireCase {
  unsigned int module, unit, subunit, m3, m2, m1;
  int dTheta;
  unsigned int pt;
  std::uint32_t address, word;
};

// clang-format off
constexpr std::array<WireCase, 6> s_wireCases{{
  // module unit subunit M3 M2   M1  dTheta pt   address   word
  {1,  5, 2, 3, 19,  85,    4,  1, 0x859ACF, 0x2B041},  // dTheta +4
  {1,  5, 2, 3, 19,  86,   -6,  9, 0x85AACF, 0x2B859},  // dTheta -5
  {1,  5, 2, 3, 19,  87,   -1,  0, 0x85BACF, 0x2B800},  // dTheta -0
  {0,  0, 0, 0,  0,   0,    0,  0, 0x000000, 0x20000},  // dTheta +0
  {1, 36, 0, 0,  0,   0,  127,  0, 0xA40000, 0x207F0},  // last Endcap unit
  {2, 15, 3, 3, 31, 127, -128, 15, 0xCFFFFF, 0x2FFFF},  // Forward, maxima
}};
// clang-format on

TgcWireLutData wireEntry(const WireCase& c) {
  TgcWireLutData entry{};
  entry.isAside = 1;
  entry.module = c.module;
  entry.unit = c.unit;
  entry.subunit = c.subunit;
  entry.m3 = c.m3;
  entry.m2 = c.m2;
  entry.m1 = c.m1;
  entry.dTheta = c.dTheta;
  entry.ptThreshold = c.pt;
  return entry;
}

json wirePayload(bool sideFolded) {
  return makePayload(
      sideFolded, "TGC Wire Coincidence",
      {"isAside", "module", "unit", "subunit"},
      {{"unit_range", {{"Endcap", {0, 36}}, {"Forward", {0, 15}}}},
       {"subunit_range", {0, 3}},
       {"M3_range", {0, 3}},
       {"M2_range", {0, 31}},
       {"M1_range", {0, 127}},
       {"m1_scan_definition", {"M3", "M2", "M1_first", "dTheta", "pt"}}},
      "wire_patterns");
}

void addWire(json& payload, int side, const WireCase& c) {
  json& scans =
      payload["wire_patterns"][std::to_string(side)][std::to_string(c.module)]
             [std::to_string(c.unit)][std::to_string(c.subunit)]["m1_scans"];
  addToM1Scans(scans, c.m3, c.m2, c.m1, json::array({c.dTheta, c.pt}));
}

bool testWire() {
  bool success = true;
  constexpr std::uint32_t signBit = TgcWireLutData::s_dThetaSignBit;

  json mc = wirePayload(true);
  for (std::size_t i = 0; i < s_wireCases.size(); ++i) {
    const WireCase& c = s_wireCases[i];
    const TgcWireLutData entry = wireEntry(c);
    success &= check(entry.address() == c.address && entry.word() == c.word,
                     "Wire case " + std::to_string(i) + ": address and word");
    addWire(mc, -1, c);
  }

  TgcWireLut lut;
  success &= check(
      lut.addPayload(mc).isSuccess() && lut.entryCount() == s_wireCases.size(),
      "Wire MC: payload read");
  for (std::size_t i = 0; i < s_wireCases.size(); ++i) {
    const WireCase& c = s_wireCases[i];
    success &= check(lut.word(true, c.address) == c.word &&
                         lut.word(false, c.address) == (c.word ^ signBit),
                     "Wire MC case " + std::to_string(i) +
                         ": A-side word, C side with the dTheta sign flipped");
  }
  const std::uint32_t afterScan =
      wireEntry({1, 5, 2, 3, 19, 88, 0, 0, 0, 0}).address();
  success &= check(!lut.word(true, afterScan), "Wire MC: no entry at M1 88");

  json data = wirePayload(false);
  addWire(data, 1, s_wireCases[0]);  // A side only
  addWire(data, 1, s_wireCases[1]);
  addWire(data, 0, {1, 5, 2, 3, 19, 86, -7, 2, 0x85AACF, 0x2B862});
  TgcWireLut perSide;
  success &= check(perSide.addPayload(data).isSuccess(), "Wire Data: read");
  success &= check(perSide.word(true, 0x85AACF) == 0x2B859u &&
                       perSide.word(false, 0x85AACF) == 0x2B862u,
                   "Wire Data: each side has its own table, not flipped");
  success &=
      check(perSide.word(true, 0x859ACF) && !perSide.word(false, 0x859ACF),
            "Wire Data: entry on the A side only");

  success &= rejectsOtherLutType<TgcWireLut>(wirePayload(true), "Wire");
  return success;
}

// --------------------------------------------------------------- Strip LUT

/// One Strip LUT entry with its firmware address and word.
/// dPhi is the JSON code: k for +k and ~k = -k - 1 for -k; 255 is no
/// segment.
struct StripCase {
  unsigned int module, unit, subunit, m3, m2, m1;
  int dPhi;
  std::uint32_t address, word;
};

// clang-format off
constexpr std::array<StripCase, 6> s_stripCases{{
  // module unit subunit M3 M2  M1  dPhi   address  word
  {1,  6, 1, 5, 11, 22,    7, 0x8D1B6D, 0x107},  // dPhi +7
  {1,  6, 1, 5, 11, 23,   -4, 0x8D1F6D, 0x003},  // dPhi -3
  {1,  6, 1, 5, 11, 24,  255, 0x8D13AD, 0x1FF},  // no segment
  {0,  0, 0, 0,  0,  1,   -1, 0x000400, 0x000},  // dPhi -0
  {1, 19, 0, 0,  0,  0,    0, 0xA60000, 0x100},  // dPhi +0, last Endcap unit
  {2,  3, 1, 7, 15, 31, -256, 0xC71FFF, 0x0FF},  // Forward, maxima
}};
// clang-format on

TgcStripLutData stripEntry(const StripCase& c) {
  TgcStripLutData entry{};
  entry.isAside = 1;
  entry.module = c.module;
  entry.unit = c.unit;
  entry.subunit = c.subunit;
  entry.m3 = c.m3;
  entry.m2 = c.m2;
  entry.m1 = c.m1;
  entry.dPhi = c.dPhi;
  return entry;
}

json stripPayload(bool sideFolded) {
  return makePayload(
      sideFolded, "TGC Strip Coincidence",
      {"isAside", "module", "unit", "subunit"},
      {{"unit_range", {{"Endcap", {0, 19}}, {"Forward", {0, 3}}}},
       {"subunit_range", {0, 1}},
       {"M3_range", {0, 7}},
       {"M2_range", {0, 15}},
       {"M1_range", {0, 31}},
       {"m1_scan_definition", {"M3", "M2", "M1_first", "dPhi"}}},
      "strip_patterns");
}

void addStrip(json& payload, int side, const StripCase& c) {
  json& scans =
      payload["strip_patterns"][std::to_string(side)][std::to_string(c.module)]
             [std::to_string(c.unit)][std::to_string(c.subunit)]["m1_scans"];
  addToM1Scans(scans, c.m3, c.m2, c.m1, json::array({c.dPhi}));
}

bool testStrip() {
  bool success = true;

  json mc = stripPayload(true);
  for (std::size_t i = 0; i < s_stripCases.size(); ++i) {
    const StripCase& c = s_stripCases[i];
    const TgcStripLutData entry = stripEntry(c);
    success &= check(entry.address() == c.address && entry.word() == c.word,
                     "Strip case " + std::to_string(i) + ": address and word");
    addStrip(mc, -1, c);
  }

  TgcStripLut lut;
  success &= check(
      lut.addPayload(mc).isSuccess() && lut.entryCount() == s_stripCases.size(),
      "Strip MC: payload read");
  for (std::size_t i = 0; i < s_stripCases.size(); ++i) {
    const StripCase& c = s_stripCases[i];
    success &= check(
        lut.word(true, c.address) == c.word &&
            lut.word(false, c.address) == c.word,
        "Strip MC case " + std::to_string(i) + ": the same word on both sides");
  }
  const std::uint32_t afterScan =
      stripEntry({1, 6, 1, 5, 11, 25, 0, 0, 0}).address();
  success &= check(!lut.word(true, afterScan), "Strip MC: no entry at M1 25");

  json data = stripPayload(false);
  addStrip(data, 1, s_stripCases[0]);  // A side only
  addStrip(data, 1, s_stripCases[1]);
  addStrip(data, 0, {1, 6, 1, 5, 11, 23, 9, 0x8D1F6D, 0x109});
  TgcStripLut perSide;
  success &= check(perSide.addPayload(data).isSuccess(), "Strip Data: read");
  success &= check(perSide.word(true, 0x8D1F6D) == 0x003u &&
                       perSide.word(false, 0x8D1F6D) == 0x109u,
                   "Strip Data: each side has its own table");
  success &=
      check(perSide.word(true, 0x8D1B6D) && !perSide.word(false, 0x8D1B6D),
            "Strip Data: entry on the A side only");

  success &= rejectsOtherLutType<TgcStripLut>(stripPayload(true), "Strip");
  return success;
}

// --------------------------------------------------------------- WCorr LUT

/// One WCorr LUT entry (corrected wire position) with its firmware address.
struct WCorrCase {
  unsigned int module, etaId, wirePos, stripPos;
  std::uint8_t wCorr;
  std::uint32_t address;
};

// clang-format off
constexpr std::array<WCorrCase, 4> s_wCorrCases{{
  // module etaId wirePos stripPos wCorr  address
  {1, 100, 2, 37, 0xA7, 0x2006496},
  {1, 100, 3, 63, 0x01, 0x20064FF},  // last position of an eta ID
  {0, 147, 1,  5, 0x42, 0x0009315},  // last Endcap eta ID
  {2,  63, 0,  0, 0xFF, 0x3003F00},  // last Forward eta ID
}};
// clang-format on

json wCorrPayload(bool sideFolded) {
  return makePayload(
      sideFolded, "TGC Wire Correction", {"isAside", "module", "etaId"},
      {{"etaId_range", {{"Endcap", {0, 147}}, {"Forward", {0, 63}}}},
       {"wirePos_range", {0, 3}},
       {"stripPos_range", {0, 63}}},
      "wire_corrections");
}

/// Set the entry in the wcorr_hex of its eta ID (two hexadecimal digits per
/// position wirePos * 64 + stripPos, 00 = no entry).
void addWCorr(json& payload, int side, const WCorrCase& c) {
  json& table = payload["wire_corrections"][std::to_string(side)]
                       [std::to_string(c.module)][std::to_string(c.etaId)];
  if (!table.contains("wcorr_hex")) {
    table["wcorr_hex"] = std::string(2 * TgcWCorrLutData::s_positions, '0');
  }
  static constexpr char hexDigits[] = "0123456789abcdef";
  std::string& hex = table["wcorr_hex"].get_ref<std::string&>();
  const unsigned int index = TgcWCorrLutData::index(c.wirePos, c.stripPos);
  hex[2 * index] = hexDigits[c.wCorr >> 4];
  hex[2 * index + 1] = hexDigits[c.wCorr & 0xF];
}

bool testWCorr() {
  bool success = true;

  json mc = wCorrPayload(true);
  for (std::size_t i = 0; i < s_wCorrCases.size(); ++i) {
    const WCorrCase& c = s_wCorrCases[i];
    success &= check(TgcWCorrLutData::address(c.module, c.etaId, c.wirePos,
                                              c.stripPos) == c.address,
                     "WCorr case " + std::to_string(i) + ": address");
    addWCorr(mc, -1, c);
  }

  TgcWCorrLut lut;
  success &= check(
      lut.addPayload(mc).isSuccess() && lut.entryCount() == s_wCorrCases.size(),
      "WCorr MC: payload read");
  for (std::size_t i = 0; i < s_wCorrCases.size(); ++i) {
    const WCorrCase& c = s_wCorrCases[i];
    success &= check(lut.wCorr(true, c.address) == c.wCorr &&
                         lut.wCorr(false, c.address) == c.wCorr,
                     "WCorr MC case " + std::to_string(i) +
                         ": the same value on both sides");
  }
  success &= check(!lut.wCorr(true, 0x2006495),
                   "WCorr MC: no entry at wirePos 1, stripPos 37");

  json data = wCorrPayload(false);
  addWCorr(data, 1, s_wCorrCases[0]);  // A side only
  addWCorr(data, 1, s_wCorrCases[2]);
  addWCorr(data, 0, {0, 147, 1, 5, 0x43, 0x0009315});
  TgcWCorrLut perSide;
  success &= check(perSide.addPayload(data).isSuccess(), "WCorr Data: read");
  success &= check(perSide.wCorr(true, 0x0009315) == 0x42 &&
                       perSide.wCorr(false, 0x0009315) == 0x43,
                   "WCorr Data: each side has its own table");
  success &=
      check(perSide.wCorr(true, 0x2006496) && !perSide.wCorr(false, 0x2006496),
            "WCorr Data: entry on the A side only");

  success &= rejectsOtherLutType<TgcWCorrLut>(wCorrPayload(true), "WCorr");
  return success;
}

}  // namespace

int main() {
  bool success = true;
  success &= testWire();
  success &= testStrip();
  success &= testWCorr();
  return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
