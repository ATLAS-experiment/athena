/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonCommonByteStream/ByteStreamFileLoop.h"

#include <algorithm>
#include <format>
#include <map>
#include <memory>
#include <stdexcept>

#include "EventStorage/pickDataReader.h"

namespace MuonR4::bs {

  unsigned int ByteStreamFileLoop::run(const std::vector<std::string>& fileNames) {
    unsigned int nEvents = 0;

    for (const std::string& fileName : fileNames) {
      if (m_config.maxEvents != 0 && nEvents >= m_config.maxEvents) break;  // do not open the remaining files
      std::unique_ptr<DataReader> reader(pickDataReader(fileName));
      if (!reader || !reader->good()) {
        throw std::runtime_error(std::format("Cannot open file {}", fileName));
      }

      while (!reader->endOfFile() && (m_config.maxEvents == 0 || nEvents < m_config.maxEvents)) {
        char* rawBuffer = nullptr;
        unsigned int size = 0;
        const DRError err = reader->getData(size, &rawBuffer);
        std::unique_ptr<char[]> buffer(rawBuffer);  // DataReader allocates with new[]

        if (err != EventStorage::DROK) {
          throw std::runtime_error(std::format("Error reading event from file {}", fileName));
        }

        const eformat::read::FullEventFragment event(reinterpret_cast<const uint32_t*>(buffer.get()));
        event.check();  // throws on a corrupted event header

        if (m_eventCallback) m_eventCallback(event);

        if (m_robCallback) {
          std::vector<eformat::read::ROBFragment> robs;
          event.robs(robs);
          for (const eformat::read::ROBFragment& rob : robs) {
            if (selected(subdetector(rob))) m_robCallback(event, rob);
          }
        }
        if (m_endEventCallback) m_endEventCallback(event);
        ++nEvents;
      }
    }
    return nEvents;
  }

  uint8_t ByteStreamFileLoop::subdetector(const eformat::read::ROBFragment& rob) {
    const uint32_t sid = rob.rob_source_id();
    const eformat::helper::SourceIdentifier sourceId(sid);
    uint8_t subdet = static_cast<uint8_t>(sourceId.subdetector_id());
    // NSW data written before end of March 2021 have a wrong source id
    if (subdet == 0) subdet = static_cast<uint8_t>((sid >> 24) & 0xff);
    return subdet;
  }

  bool ByteStreamFileLoop::selected(const uint8_t subdet) const {
    if (m_config.allSubdetectors) return true;
    if (m_config.subdetectors.empty()) return isMuon(subdet);
    return std::find(m_config.subdetectors.begin(), m_config.subdetectors.end(), subdet) != m_config.subdetectors.end();
  }

  std::vector<uint8_t> ByteStreamFileLoop::subdetectorsFor(const std::string& name) {
    // eformat::SubDetector values for the muon systems
    static const std::map<std::string, std::vector<uint8_t>> systems = {
        {"MDT", {0x61, 0x62, 0x63, 0x64}},  // barrel A/C, endcap A/C
        {"RPC", {0x65, 0x66}},              // barrel A/C
        {"TGC", {0x67, 0x68}},              // endcap A/C
        {"CSC", {0x69, 0x6A}},              // endcap A/C
        {"MMG", {0x6B, 0x6C}},              // MUON_MMEGA_ENDCAP_A/C_SIDE
        {"STG", {0x6D, 0x6E}},              // MUON_STGC_ENDCAP_A/C_SIDE
    };
    if (const auto it = systems.find(name); it != systems.end()) return it->second;

    std::size_t pos = 0;
    const unsigned long value = std::stoul(name, &pos, 0);  // accepts 0x.. hex notation
    if (pos != name.size() || value > 0xff) {
      throw std::invalid_argument(std::format("Unknown subdetector '{}'", name));
    }
    return {static_cast<uint8_t>(value)};
  }

}  // namespace MuonR4::bs
