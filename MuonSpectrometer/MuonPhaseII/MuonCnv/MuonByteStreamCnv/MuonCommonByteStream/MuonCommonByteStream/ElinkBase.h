/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_ELINKBASE_H
#define MUONCOMMONBYTESTREAM_ELINKBASE_H

#include <cstddef>
#include <cstdint>
#include <span>

#include "MuonCommonByteStream/FelixHeader.h"

namespace MuonR4::bs {

  /**
   * @brief Common base for all FELIX-framed elink packets
   *
   * Decodes the FELIX header (through FelixHeader) and gives access to the packet
   * payload. It knows nothing about the system: the typed resource (elink) id and
   * the payload decoding are implemented by the derived classes.
   *
   * Elinks are neither copyable nor movable: decoded objects (e.g. hits) may keep a
   * pointer to their parent elink. Store them through std::unique_ptr.
   *
   * The packet()/payload() spans point into the ROD data: they are valid only as long
   * as the ROB fragment buffer is alive.
   */
  class ElinkBase : public FelixHeader {
   public:
    ElinkBase(std::span<const uint32_t> data, LengthUnit unit);
    virtual ~ElinkBase() = default;

    ElinkBase(const ElinkBase&) = delete;
    ElinkBase& operator=(const ElinkBase&) = delete;
    ElinkBase(ElinkBase&&) = delete;
    ElinkBase& operator=(ElinkBase&&) = delete;

    /// number of 32-bit words consumed by this elink in the ROD data (FELIX header included)
    std::size_t nwords() const { return m_packet.size(); }

    /// the whole packet, FELIX header included
    std::span<const uint32_t> packet() const { return m_packet; }
    /// the packet after the FELIX header
    std::span<const uint32_t> payload() const { return m_packet.subspan(s_headerWords); }

   private:
    std::span<const uint32_t> m_packet;
  };

}  // namespace MuonR4::bs

#endif  // MUONCOMMONBYTESTREAM_ELINKBASE_H
