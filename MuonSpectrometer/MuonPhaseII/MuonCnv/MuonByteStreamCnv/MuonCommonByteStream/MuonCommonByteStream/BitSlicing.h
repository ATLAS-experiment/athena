/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_BITSLICING_H
#define MUONCOMMONBYTESTREAM_BITSLICING_H

/**
 * @file BitSlicing.h
 * @brief Common bit-slicing utilities for the Phase-II muon bytestream decoders.
 *
 * Bit numbering convention (inherited from MuonNSWCommonDecode trigger decoders):
 *   the bytestream is seen as a continuous stream of bits, numbered MSB-first:
 *   bit 0 is the MSB of the first word, bit 31 is the LSB of the first word,
 *   bit 32 is the MSB of the second word, and so on.
 *
 * Data formats are described as ordered lists of field sizes (in bits), read
 * sequentially from the MSB with decode_and_advance (or BitReader, see BitReader.h).
 * Use sumBits() in a static_assert to check that a word/block is fully described.
 */

#include <bit>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <format>
#include <initializer_list>
#include <limits>
#include <span>
#include <stdexcept>
#include <type_traits>

namespace MuonR4::bs {

  /// @brief Sum of a list of field sizes (use in static_assert to check a format description)
  constexpr std::size_t sumBits(std::initializer_list<std::size_t> sizes) {
    std::size_t sum{0};
    for (const std::size_t s : sizes) sum += s;
    return sum;
  }

  /// @brief Mask with the @p nBits lowest bits set; safe also for nBits == digits of T
  template <typename T>
  constexpr T lowMask(const std::size_t nBits) {
    static_assert(std::is_unsigned_v<T>, "lowMask requires an unsigned type");
    if (nBits == 0) return T{0};
    if (nBits >= std::numeric_limits<T>::digits) return std::numeric_limits<T>::max();
    // shift by digits - nBits in [1, digits - 1]: never by the full width
    return static_cast<T>(std::numeric_limits<T>::max() >> (std::numeric_limits<T>::digits - nBits));
  }

  /**
   * @brief Decode bits [start, end] (included, MSB-first) from a span of words
   *
   * @tparam Target Type of the value that is decoded
   * @tparam Source Type of the words in the data
   * @param words Data
   * @param start Start of value in bits
   * @param end Last bit of the value (included)
   * @return Target Decoded value
   * @throws std::runtime_error if the range is invalid or does not fit into Target
   */
  template <typename Target, typename Source>
  Target bit_slice(const std::span<const Source> words, const std::size_t start, const std::size_t end) {
    static_assert(std::is_unsigned_v<Target> && std::is_unsigned_v<Source>, "bit_slice requires unsigned types");
    constexpr std::size_t wordSize = sizeof(Source) * CHAR_BIT;
    const std::size_t n = end / wordSize;
    const std::size_t m = start / wordSize;

    if (end < start) {
      throw std::runtime_error(std::format("End must be larger than start ({} vs {})", start, end));
    }
    if (n >= std::size(words)) {
      throw std::runtime_error(std::format("End index ({}) out of range (number of words: {})", n, std::size(words)));
    }
    if (sizeof(Target) < sizeof(Source) * (n - m + 1)) {
      throw std::runtime_error(std::format("Target type (size {}) too small to fit result of bit_slice given start {} "
                                           "and end {} and source size {}", sizeof(Target), start, end, sizeof(Source)));
    }

    Target s{};
    for (std::size_t i = m; i <= n; ++i) {
      // shift in two steps: a single shift by wordSize would be UB when Target and Source have
      // the same width (then only one word is read, checked above, and s is still 0 here)
      s = static_cast<Target>(static_cast<Target>(s << (wordSize - 1)) << 1) | static_cast<Target>(words[i]);
    }
    s >>= (n + 1) * wordSize - (end + 1);
    s &= lowMask<Target>(end - start + 1);
    return s;
  }

  /**
   * @brief Decode bits from data of words and advance the read pointer
   * @param start Read pointer (start of value in bits), increased by @p size
   * @param size Number of bits to be decoded
   */
  template <typename Target, typename Source>
  Target decode_and_advance(const std::span<const Source> words, std::size_t& start, const std::size_t size) {
    const Target res = bit_slice<Target, Source>(words, start, start + size - 1);
    start += size;
    return res;
  }

  /// @brief Decode bits at read pointer + offset, without advancing the read pointer
  template <typename Target, typename Source>
  Target decode_at_loc(const std::span<const Source> words, const std::size_t start, const int offset, const std::size_t size) {
    return bit_slice<Target, Source>(words, start + offset, start + size + offset - 1);
  }

  /// @brief Returns the most significant bit set in a number, -1 if none
  template <class T>
  constexpr int8_t max_bit(const T number) {
    return std::bit_width(static_cast<std::make_unsigned_t<T>>(number)) - 1;
  }

  /// @brief Returns the least significant bit set in a number, -1 if none
  template <class T>
  constexpr int8_t min_bit(const T number) {
    if (number == 0) return -1;
    return std::countr_zero(static_cast<std::make_unsigned_t<T>>(number));
  }

  /// @brief Mask of @p num_bits bits starting at (LSB-based) @p first_bit
  template <class Out>
  constexpr Out fill_bitmask(const uint8_t first_bit, const uint8_t num_bits) {
    return static_cast<Out>(lowMask<std::make_unsigned_t<Out>>(num_bits) << first_bit);
  }

}  // namespace MuonR4::bs

#endif  // MUONCOMMONBYTESTREAM_BITSLICING_H
