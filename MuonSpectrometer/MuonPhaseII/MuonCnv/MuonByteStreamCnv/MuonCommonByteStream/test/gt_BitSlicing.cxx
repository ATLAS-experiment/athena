/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/**
 * @brief Tests for the common bit-slicing utilities and BitReader
 * (bit_slice tests ported from MuonNSWCommonDecode/test/gt_DecodeHelper.cxx)
 */

#include <AsgTesting/UnitTest.h>
#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

#include "MuonCommonByteStream/BitReader.h"
#include "MuonCommonByteStream/BitSlicing.h"
#include "MuonCommonByteStream/Checksum.h"
#include "MuonCommonByteStream/DecodeError.h"

using namespace MuonR4::bs;

TEST(BitSlicing, bitSliceShort) {
  const auto bytestream = std::array{0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};
  const auto res = bit_slice<std::uint64_t, std::uint32_t>({bytestream.data(), bytestream.size()}, 0, 2);
  EXPECT_EQ(res, 0b111ULL);
}

TEST(BitSlicing, bitSliceLong) {
  const auto bytestream = std::array{0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU,
                                     0xFFU,       0x0U,        0x0U,        0x0U,        0x0U};
  const auto res = bit_slice<std::uint64_t, std::uint32_t>({bytestream.data(), bytestream.size()}, 159, 161);
  EXPECT_EQ(res, 0b100ULL);
}

TEST(BitSlicing, bitSliceFullWordSameType) {
  // full 32-bit word into a 32-bit target: must not shift by the full type width
  const auto bytestream = std::array{0x12345678U, 0x9abcdef0U};
  const auto res = bit_slice<std::uint32_t, std::uint32_t>({bytestream.data(), bytestream.size()}, 32, 63);
  EXPECT_EQ(res, 0x9abcdef0U);
}

TEST(BitSlicing, bitSliceThrowsEndSmallerStart) {
  const auto bytestream = std::array{0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};
  constexpr auto func = bit_slice<std::uint64_t, std::uint32_t>;
  EXPECT_THROW(func({bytestream.data(), bytestream.size()}, 2, 0), std::runtime_error);
}

TEST(BitSlicing, bitSliceThrowsEndOutOfRange) {
  const auto bytestream = std::array{0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};
  constexpr auto func = bit_slice<std::uint64_t, std::uint32_t>;
  EXPECT_THROW(func({bytestream.data(), bytestream.size()}, 0, 100), std::runtime_error);
}

TEST(BitSlicing, bitSliceThrowsTypeTooSmall) {
  const auto bytestream = std::array{0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};
  constexpr auto func = bit_slice<std::uint32_t, std::uint32_t>;
  EXPECT_THROW(func({bytestream.data(), bytestream.size()}, 0, 63), std::runtime_error);
}

TEST(BitSlicing, decodeAndAdvance) {
  const auto bytestream = std::array{0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};
  std::size_t start{10};
  const auto res = decode_and_advance<std::uint64_t, std::uint32_t>({bytestream.data(), bytestream.size()}, start, 5);
  EXPECT_EQ(res, 0b11111U);
  EXPECT_EQ(start, 15U);
}

TEST(BitSlicing, helpers) {
  static_assert(sumBits({8, 10, 6, 8}) == 32);
  static_assert(lowMask<std::uint32_t>(32) == 0xFFFFFFFFU);
  static_assert(min_bit<std::uint32_t>(0b01100000) == 5);
  static_assert(min_bit<std::uint32_t>(0) == -1);
  static_assert(max_bit<std::uint32_t>(0b01100000) == 6);
  static_assert(max_bit<std::uint32_t>(0) == -1);
  static_assert(fill_bitmask<std::uint32_t>(4, 4) == 0xF0U);
  SUCCEED();
}

TEST(BitReader, sequentialRead) {
  const auto words = std::array{0xABCD1234U, 0x80000001U};
  BitReader r({words.data(), words.size()});
  EXPECT_EQ(r.read(16), 0xABCDU);
  EXPECT_EQ(r.read(4), 0x1U);
  EXPECT_EQ(r.read(12), 0x234U);
  EXPECT_EQ(r.position(), 32U);
  EXPECT_EQ(r.peek(0, 1), 1U);  // MSB of the second word, not consumed
  EXPECT_EQ(r.position(), 32U);
  r.skip(31);
  EXPECT_EQ(r.read(1), 1U);
  EXPECT_EQ(r.bitsLeft(), 0U);
}

TEST(BitReader, readAcrossWords) {
  const auto words = std::array{0x000000FFU, 0xF0000000U};
  BitReader r({words.data(), words.size()}, 24);
  EXPECT_EQ(r.read<std::uint64_t>(12), 0xFFFU);
  EXPECT_EQ(r.read(0), 0U);
}

TEST(BitReader, wideFieldsAcrossThreeWords) {
  // fields longer than 32 bits not aligned to a word span 3 words
  const auto words = std::array{0x000000ABU, 0xCDEF0123U, 0x456789ABU, 0xCDEF0000U};
  BitReader r({words.data(), words.size()}, 24);
  EXPECT_EQ(r.read<std::uint64_t>(64), 0xABCDEF0123456789ULL);
  EXPECT_EQ(r.position(), 88U);
  BitReader r40({words.data(), words.size()}, 28);
  EXPECT_EQ(r40.read<std::uint64_t>(40), 0xBCDEF01234ULL);
  EXPECT_EQ(r40.peek<std::uint64_t>(0, 33), 0xACF13579ULL);  // bits 68..100
}

TEST(BitReader, outOfRangeThrows) {
  const auto words = std::array{0x0U};
  BitReader r({words.data(), words.size()});
  r.skip(30);
  try {
    r.read(4);
    FAIL() << "exception expected";
  } catch (const DecodeException& e) {
    EXPECT_EQ(e.code(), CommonError::OutOfRange);
    EXPECT_EQ(e.wordsToSkip(), DecodeException::SkipPacket);
  }
  EXPECT_THROW(r.seek(33), DecodeException);
}

TEST(DecodeError, errorCodes) {
  const std::error_code code = CommonError::FlxStatus;
  EXPECT_EQ(code, CommonError::FlxStatus);
  EXPECT_NE(code, CommonError::FlxLength);
  EXPECT_STREQ(code.category().name(), "MuonCommon");
  EXPECT_EQ(code.message(), "FELIX header status not 0");
  EXPECT_TRUE(static_cast<bool>(code));
}

TEST(Checksum, parityAndCrc) {
  static_assert(wordParity(0b1011) == 1);
  static_assert(wordParity(0b1011, 1) == 0);
  const auto words = std::array{0x12345678U, 0xABCD0000U};
  // 0x1234 ^ 0x5678 ^ (padding detected: last word upper half excluded)
  EXPECT_EQ(xor16Crc({words.data(), words.size()}), 0x1234 ^ 0x5678);
}

ATLAS_GOOGLE_TEST_MAIN
