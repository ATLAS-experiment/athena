/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonCommonByteStream/FelixHeader.h"

#include <format>
#include <stdexcept>

#include "MuonCommonByteStream/BitReader.h"
#include "MuonCommonByteStream/BitWriter.h"
#include "MuonCommonByteStream/DecodeError.h"

namespace MuonR4::bs {

  FelixHeader::FelixHeader(const std::span<const uint32_t> data, const LengthUnit unit) : m_unit(unit) {
    if (data.size() < s_headerWords) {
      throw DecodeException(CommonError::TooShort,
                            std::format("Data shorter than FELIX header: provided {} words, expected {}", data.size(), s_headerWords));
    }

    BitReader reader(data.first(s_headerWords));
    m_status = reader.read<uint16_t>(s_statusBits);
    m_length = reader.read<uint16_t>(s_lengthBits);
    m_elinkWord = reader.read(s_elinkBits);

    if (m_status != 0) {
      throw DecodeException(CommonError::FlxStatus, std::format("Packet status in FELIX header 0x{:x}", m_status));
    }

    if (packetWords() < s_headerWords) {
      throw DecodeException(CommonError::FlxLength,
                            std::format("Packet length in FELIX header ({}) shorter than the header itself", m_length));
    }

    if (packetWords() > data.size()) {
      throw DecodeException(CommonError::FlxLength,
                            std::format("Packet length in FELIX header ({} words) is larger than available data ({} words)",
                                        packetWords(), data.size()));
    }
  }

  std::array<uint32_t, FelixHeader::s_headerWords> FelixHeader::encode(const uint32_t elinkWord, const std::size_t payloadBits,
                                                                    const LengthUnit unit, const uint16_t status) {
    constexpr std::size_t headerBytes = s_headerWords * sizeof(uint32_t);
    std::size_t length = 0;
    if (unit == LengthUnit::Bytes) {
      if (payloadBits % 8 != 0) {
        throw std::invalid_argument(std::format("FELIX payload of {} bits is not a whole number of bytes", payloadBits));
      }
      length = headerBytes + payloadBits / 8;
    } else {
      if (payloadBits % 32 != 0) {
        throw std::invalid_argument(std::format("FELIX payload of {} bits is not a whole number of 32-bit words", payloadBits));
      }
      length = s_headerWords + payloadBits / 32;
    }
    if (length > lowMask<std::size_t>(s_lengthBits)) {
      throw std::invalid_argument(std::format("FELIX packet length {} does not fit in {} bits", length, s_lengthBits));
    }

    BitWriter w;
    w.write(status, s_statusBits);
    w.write(length, s_lengthBits);
    w.write(elinkWord, s_elinkBits);
    return {w.words()[0], w.words()[1]};
  }

  std::optional<std::size_t> FelixHeader::peekPacketWords(const std::span<const uint32_t> data, const LengthUnit unit) {
    if (data.size() < s_headerWords) return std::nullopt;
    const std::size_t words = toWords(bit_slice<uint32_t, uint32_t>(data, s_statusBits, s_statusBits + s_lengthBits - 1), unit);
    if (words < s_headerWords || words > data.size()) return std::nullopt;
    return words;
  }

}  // namespace MuonR4::bs
