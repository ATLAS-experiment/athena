/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_CHECKSUM_H
#define MUONCOMMONBYTESTREAM_CHECKSUM_H

#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>

namespace MuonR4::bs {

  /// @brief Parity of a word, xor-ed with an input parity @p p (0 or 1)
  constexpr uint8_t wordParity(const uint32_t w, const uint8_t p = 0) {
    return static_cast<uint8_t>(p ^ (std::popcount(w) & 0x1));
  }

  /**
   * @brief 8-bit one's-complement checksum of a byte buffer (as used by the VMM ROC)
   *
   * Over a buffer that includes a checksum computed in the same way (with the checksum
   * byte set to 0), the result is 0. The carry is added back until none is left: the Run-3
   * code (NSWElink::test_checksum) did it twice only, which is not enough for packets longer
   * than 257 bytes (the two agree whenever two folds are enough).
   */
  inline uint8_t onesComplement8(const std::span<const std::byte> buffer) {
    unsigned int sum = 0;
    for (const std::byte b : buffer) sum += std::to_integer<unsigned int>(b);
    while (sum >> 8) sum = (sum & 0xff) + (sum >> 8);  // add the carry bits back
    return static_cast<uint8_t>((~sum) & 0xff);
  }

  /**
   * @brief 16-bit xor CRC over 32-bit words (as used by the NSW trigger processors)
   *
   * The last word can be either 16b CRC + 16b zero padding (added by the swROD) or
   * 16b of valid data + 16b CRC: in the second case its upper half is included.
   */
  inline uint16_t xor16Crc(const std::span<const uint32_t> data) {
    if (data.empty()) return 0;
    uint16_t crc = 0;
    // unsafe if the CRC can be 0x0000, but it should never be the case
    const bool hasPadding = (data.back() & 0xFFFF) == 0;
    for (std::size_t i = 0; i + 1 < data.size(); ++i) {
      crc ^= static_cast<uint16_t>((data[i] >> 16) & 0xFFFF);
      crc ^= static_cast<uint16_t>(data[i] & 0xFFFF);
    }
    if (!hasPadding) crc ^= static_cast<uint16_t>((data.back() >> 16) & 0xFFFF);
    return crc;
  }

}  // namespace MuonR4::bs

#endif  // MUONCOMMONBYTESTREAM_CHECKSUM_H
