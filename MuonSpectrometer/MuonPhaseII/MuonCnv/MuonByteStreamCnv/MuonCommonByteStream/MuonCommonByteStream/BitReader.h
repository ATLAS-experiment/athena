/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_BITREADER_H
#define MUONCOMMONBYTESTREAM_BITREADER_H

#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <span>
#include <stdexcept>
#include <type_traits>

#include "MuonCommonByteStream/BitSlicing.h"
#include "MuonCommonByteStream/DecodeError.h"

namespace MuonR4::bs {

  /**
   * @brief Sequential reader of a span of 32-bit words (MSB-first bit numbering)
   *
   * Wraps decode_and_advance / decode_at_loc keeping the data and the read pointer together:
   * @code
   *   BitReader r(payload);
   *   const auto bcid = r.read(12);
   *   const auto l1id = r.read<uint64_t>(32);
   * @endcode
   * Reading beyond the end of the data throws DecodeException(CommonError::OutOfRange, SkipPacket).
   * The reader does not own the data.
   */
  class BitReader {
   public:
    static constexpr std::size_t s_wordBits = 32;

    explicit BitReader(const std::span<const uint32_t> data, const std::size_t startBit = 0) : m_data(data), m_pos(startBit) {}

    /// read @p size bits and advance (@p size must fit in T, at most 64 bits)
    template <typename T = uint32_t>
    T read(const std::size_t size) {
      const T value = peek<T>(0, size);
      m_pos += size;
      return value;
    }

    /// read @p size bits at the current position + @p offset, without advancing
    template <typename T = uint32_t>
    T peek(const std::size_t offset, const std::size_t size) const {
      static_assert(std::is_unsigned_v<T> && sizeof(T) <= sizeof(uint64_t), "BitReader reads into unsigned types up to 64 bits");
      if (size == 0) return T{0};
      if (size > std::numeric_limits<T>::digits) {
        throw std::invalid_argument(std::format("Cannot read {} bits into a {}-bit type", size, std::numeric_limits<T>::digits));
      }
      const std::size_t start = m_pos + offset;
      check(start, size);
      // Fields wider than 32 bits may span three words and must be read in two parts.
      if constexpr (std::numeric_limits<T>::digits > s_wordBits) {
        if (size > s_wordBits) {
          const std::size_t highBits = size - s_wordBits;
          const uint64_t high = sliceUpTo32(start, highBits);
          const uint64_t low = sliceUpTo32(start + highBits, s_wordBits);
          return static_cast<T>((high << s_wordBits) | low);
        }
      }
      return static_cast<T>(sliceUpTo32(start, size));
    }

    /// advance by @p size bits
    void skip(const std::size_t size) {
      check(m_pos, size);
      m_pos += size;
    }

    /// move the read pointer to an absolute bit position
    void seek(const std::size_t bit) {
      check(bit, 0);
      m_pos = bit;
    }

    std::size_t position() const { return m_pos; }
    std::size_t totalBits() const { return m_data.size() * s_wordBits; }
    std::size_t bitsLeft() const { return m_pos < totalBits() ? totalBits() - m_pos : 0; }
    std::span<const uint32_t> data() const { return m_data; }

   private:
    /// @p size (1..32) bits at absolute position @p start (range already checked): spans at most 2 words
    uint64_t sliceUpTo32(const std::size_t start, const std::size_t size) const {
      return bit_slice<uint64_t, uint32_t>(m_data, start, start + size - 1);
    }

    void check(const std::size_t from, const std::size_t size) const {
      if (from + size > totalBits()) {
        throw DecodeException(CommonError::OutOfRange,
                              std::format("Reading {} bits at position {} beyond the end of the data ({} bits)", size, from, totalBits()),
                              DecodeException::SkipPacket);
      }
    }

    std::span<const uint32_t> m_data;
    std::size_t m_pos{0};
  };

}  // namespace MuonR4::bs

#endif  // MUONCOMMONBYTESTREAM_BITREADER_H
