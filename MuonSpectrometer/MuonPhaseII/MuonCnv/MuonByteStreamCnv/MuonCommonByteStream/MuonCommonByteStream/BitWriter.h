/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_BITWRITER_H
#define MUONCOMMONBYTESTREAM_BITWRITER_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <span>
#include <stdexcept>
#include <vector>

#include "MuonCommonByteStream/BitSlicing.h"

namespace MuonR4::bs {

  /**
   * @brief Sequential MSB-first bit writer: the inverse of BitReader
   *
   * Fields are appended in reading order with the same field sizes used for decoding
   * (e.g. the field-size lists of the system data formats). The last word is zero-padded: words() always
   * returns whole 32-bit words, position() the number of bits actually written.
   *
   * Errors in the input (a value not fitting in its field) are programming/input errors,
   * not data errors: they throw std::invalid_argument.
   */
  class BitWriter {
   public:
    static constexpr std::size_t s_wordBits = 32;

    BitWriter() = default;

    /// @brief Append the @p size lowest bits of @p value (MSB first)
    /// @throws std::invalid_argument if size > 64 or value does not fit in size bits
    void write(const uint64_t value, std::size_t size) {
      if (size > 64) throw std::invalid_argument(std::format("BitWriter: cannot write {} bits at once (max 64)", size));
      if (size < 64 && (value >> size) != 0) {
        throw std::invalid_argument(std::format("BitWriter: value 0x{:x} does not fit in {} bits", value, size));
      }
      while (size > 0) {
        const std::size_t used = m_bits % s_wordBits;
        if (used == 0) m_words.push_back(0);
        const std::size_t free = s_wordBits - used;
        const std::size_t n = std::min(free, size);
        // the n most significant of the remaining size bits, placed right after the used bits
        const uint32_t chunk = static_cast<uint32_t>((value >> (size - n)) & lowMask<uint64_t>(n));
        m_words.back() |= chunk << (free - n);
        size -= n;
        m_bits += n;
      }
    }

    /// @brief Append zero bits
    void skip(std::size_t size) {
      while (size > 0) {
        const std::size_t n = std::min<std::size_t>(size, 64);
        write(0, n);
        size -= n;
      }
    }

    /// @brief Zero-pad to the next multiple of @p alignment bits (default: next 32-bit word)
    void padTo(const std::size_t alignment = s_wordBits) {
      if (alignment == 0) throw std::invalid_argument("BitWriter: alignment must be > 0");
      if (const std::size_t rest = m_bits % alignment; rest != 0) skip(alignment - rest);
    }

    /// @brief Append whole 32-bit words (fast path if the writer is word-aligned)
    void writeWords(const std::span<const uint32_t> words) {
      if (m_bits % s_wordBits == 0) {
        m_words.insert(m_words.end(), words.begin(), words.end());
        m_bits += words.size() * s_wordBits;
      } else {
        for (const uint32_t w : words) write(w, s_wordBits);
      }
    }

    /// number of bits written
    std::size_t position() const { return m_bits; }
    /// written data, the last word zero-padded
    const std::vector<uint32_t>& words() const { return m_words; }
    std::span<const uint32_t> data() const { return m_words; }

    void clear() {
      m_words.clear();
      m_bits = 0;
    }

   private:
    std::vector<uint32_t> m_words;
    std::size_t m_bits{0};
  };

}  // namespace MuonR4::bs

#endif  // MUONCOMMONBYTESTREAM_BITWRITER_H
