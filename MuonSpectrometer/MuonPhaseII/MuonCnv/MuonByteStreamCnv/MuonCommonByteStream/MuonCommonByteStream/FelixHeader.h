/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_FELIXHEADER_H
#define MUONCOMMONBYTESTREAM_FELIXHEADER_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "MuonCommonByteStream/BitSlicing.h"

namespace MuonR4::bs {

  /**
   * @brief Unit of the length field in the FELIX header
   *
   * The same 16-bit field is interpreted differently depending on the data stream:
   *  - Bytes: VMM L1A data (NSW detector readout) -> packet length in bytes, FELIX header included
   *  - Words: NSW trigger processor data -> packet length in 32-bit words, FELIX header included
   * In both cases the packet is 32-bit aligned by the swROD (zero padding), so the
   * number of words occupied by a packet is ceil(bytes / 4).
   */
  enum class LengthUnit { Bytes, Words };

  /**
   * @brief The 2-word FELIX header that precedes every elink packet in the ROD data
   *
   * Layout (MSB-first):
   *   word 0: [ status (16) | length (16) ]
   *   word 1: [ elink (logical) id (32) ]
   *
   * Usable as a plain value (e.g. to inspect a packet) or as base of ElinkBase.
   * Note: the destructor is intentionally non-virtual; never delete an elink through a FelixHeader*.
   */
  class FelixHeader {
   public:
    static constexpr std::size_t s_headerWords = 2;

    // Field sizes, in reading order (MSB-first)
    static constexpr std::size_t s_statusBits = 16;
    static constexpr std::size_t s_lengthBits = 16;
    static constexpr std::size_t s_elinkBits = 32;
    static_assert(sumBits({s_statusBits, s_lengthBits, s_elinkBits}) == s_headerWords * 32);

    /// @brief Decode the header at the beginning of @p data
    /// @throws DecodeException (StopDecoding) on short data, status != 0 or inconsistent length
    FelixHeader(std::span<const uint32_t> data, LengthUnit unit);

    /// @brief Read only the packet size in words, without any check on the status
    /// @return nullopt if the length is not usable (shorter than the header or larger than the data)
    static std::optional<std::size_t> peekPacketWords(std::span<const uint32_t> data, LengthUnit unit);

    /**
     * @brief Encode the FELIX header of a packet (the inverse of the constructor)
     * @param payloadBits size of the payload following the header: a multiple of 8 for
     *        LengthUnit::Bytes (the swROD pads the packet to 32 bits), of 32 for LengthUnit::Words
     * @throws std::invalid_argument if the payload size does not match the unit or the
     *         length does not fit in the 16-bit field
     */
    static std::array<uint32_t, s_headerWords> encode(uint32_t elinkWord, std::size_t payloadBits, LengthUnit unit,
                                                      uint16_t status = 0);

    /// @brief Packet size in words for a given raw length field
    static constexpr std::size_t toWords(const std::size_t length, const LengthUnit unit) {
      return unit == LengthUnit::Bytes ? (length + sizeof(uint32_t) - 1) / sizeof(uint32_t) : length;
    }

    uint16_t status() const { return m_status; }
    /// raw length field (bytes or words depending on lengthUnit())
    uint16_t length() const { return m_length; }
    LengthUnit lengthUnit() const { return m_unit; }
    uint32_t elinkWord() const { return m_elinkWord; }

    /// packet size in bytes (FELIX header included)
    std::size_t packetBytes() const { return m_unit == LengthUnit::Bytes ? m_length : m_length * sizeof(uint32_t); }
    /// packet size in 32-bit words (FELIX header included)
    std::size_t packetWords() const { return toWords(m_length, m_unit); }

   private:
    uint16_t m_status{};
    uint16_t m_length{};
    LengthUnit m_unit{LengthUnit::Bytes};
    uint32_t m_elinkWord{};
  };

}  // namespace MuonR4::bs

#endif  // MUONCOMMONBYTESTREAM_FELIXHEADER_H
