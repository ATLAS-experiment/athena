/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_BYTESTREAMFILELOOP_H
#define MUONCOMMONBYTESTREAM_BYTESTREAMFILELOOP_H

#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "eformat/eformat.h"

namespace MuonR4::bs {

  /// @brief Configuration of the bytestream file loop
  struct LoopConfig {
    unsigned int maxEvents{0};                  ///< 0 = all events
    std::vector<uint8_t> subdetectors;          ///< eformat subdetector ids to process; empty = all muon ones
    bool allSubdetectors{false};                ///< process also non-muon ROBs (ignores subdetectors)
  };

  /**
   * @brief Minimal loop over RAW bytestream files, shared by the dumper applications
   *
   * For every event the (optional) event callback is called, then the ROB callback for
   * every selected ROB, then the end-of-event callback (e.g. to fill an ntuple entry).
   * ROBs failing eformat checks are still passed to the callback: the decoders record
   * the failure (RobDecoderBase::decode).
   */
  class ByteStreamFileLoop {
   public:
    using EventCallback = std::function<void(const eformat::read::FullEventFragment&)>;
    using RobCallback = std::function<void(const eformat::read::FullEventFragment&, const eformat::read::ROBFragment&)>;

    explicit ByteStreamFileLoop(LoopConfig config = {}) : m_config(std::move(config)) {}

    void onEvent(EventCallback cb) { m_eventCallback = std::move(cb); }
    void onRob(RobCallback cb) { m_robCallback = std::move(cb); }
    void onEndEvent(EventCallback cb) { m_endEventCallback = std::move(cb); }

    /// @brief Run on the given files, stopping after LoopConfig::maxEvents events (if not 0)
    /// @return number of processed events
    /// @throws std::runtime_error if a file cannot be opened or an event cannot be read
    /// @throws the eformat exception (a std::exception) of a corrupted event header: it stops the loop
    unsigned int run(const std::vector<std::string>& fileNames);

    /// subdetector id of a ROB, with the fix for NSW data written before end of March 2021 (subdetector 0)
    static uint8_t subdetector(const eformat::read::ROBFragment& rob);
    /// true for muon subdetectors (0x6X)
    static bool isMuon(uint8_t subdet) { return (subdet & 0xF0) == 0x60; }
    /// subdetector ids for a system name (MDT, RPC, TGC, CSC, MMG, STG) or a hex/decimal number
    static std::vector<uint8_t> subdetectorsFor(const std::string& name);

   private:
    bool selected(uint8_t subdet) const;

    LoopConfig m_config;
    EventCallback m_eventCallback;
    RobCallback m_robCallback;
    EventCallback m_endEventCallback;
  };

}  // namespace MuonR4::bs

#endif  // MUONCOMMONBYTESTREAM_BYTESTREAMFILELOOP_H
