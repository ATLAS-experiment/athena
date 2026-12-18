/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/**
 * @brief Tests for FelixHeader and ElinkBase
 */

#include <AsgTesting/UnitTest.h>
#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <system_error>

#include "MuonCommonByteStream/DecodeError.h"
#include "MuonCommonByteStream/ElinkBase.h"
#include "MuonCommonByteStream/FelixHeader.h"

using namespace MuonR4::bs;

namespace {
  constexpr uint32_t flxWord(uint16_t status, uint16_t length) { return (static_cast<uint32_t>(status) << 16) | length; }

  std::error_code codeOf(const std::span<const uint32_t> data, const LengthUnit unit) {
    try {
      FelixHeader h(data, unit);
    } catch (const DecodeException& e) {
      return e.code();
    }
    return {};
  }
}  // namespace

TEST(FelixHeader, decodeBytes) {
  // 16 bytes = 4 words
  const auto data = std::array{flxWord(0, 16), 0xCAFECAFEU, 0x1U, 0x2U, 0x3U};
  const FelixHeader h({data.data(), data.size()}, LengthUnit::Bytes);
  EXPECT_EQ(h.status(), 0);
  EXPECT_EQ(h.length(), 16);
  EXPECT_EQ(h.packetBytes(), 16U);
  EXPECT_EQ(h.packetWords(), 4U);
  EXPECT_EQ(h.elinkWord(), 0xCAFECAFEU);
}

TEST(FelixHeader, decodeBytesRoundsUp) {
  // VMM null packet: 10 bytes -> 3 words
  const auto data = std::array{flxWord(0, 10), 0x0U, 0x0U};
  const FelixHeader h({data.data(), data.size()}, LengthUnit::Bytes);
  EXPECT_EQ(h.packetWords(), 3U);
}

TEST(FelixHeader, decodeWords) {
  const auto data = std::array{flxWord(0, 3), 0x0U, 0x0U, 0x0U};
  const FelixHeader h({data.data(), data.size()}, LengthUnit::Words);
  EXPECT_EQ(h.packetWords(), 3U);
  EXPECT_EQ(h.packetBytes(), 12U);
}

TEST(FelixHeader, errors) {
  const auto shortData = std::array{flxWord(0, 8)};
  EXPECT_EQ(codeOf({shortData.data(), shortData.size()}, LengthUnit::Bytes), CommonError::TooShort);

  const auto badStatus = std::array{flxWord(1, 8), 0x0U};
  EXPECT_EQ(codeOf({badStatus.data(), badStatus.size()}, LengthUnit::Bytes), CommonError::FlxStatus);

  const auto tooLong = std::array{flxWord(0, 17), 0x0U, 0x0U, 0x0U};
  EXPECT_EQ(codeOf({tooLong.data(), tooLong.size()}, LengthUnit::Bytes), CommonError::FlxLength);

  const auto tooShortLength = std::array{flxWord(0, 1), 0x0U};
  EXPECT_EQ(codeOf({tooShortLength.data(), tooShortLength.size()}, LengthUnit::Words), CommonError::FlxLength);
}

TEST(FelixHeader, peekPacketWords) {
  const auto data = std::array{flxWord(0xff, 12), 0x0U, 0x0U, 0x0U};
  // status is ignored by peek
  EXPECT_EQ(FelixHeader::peekPacketWords({data.data(), data.size()}, LengthUnit::Bytes), 3U);
  EXPECT_FALSE(FelixHeader::peekPacketWords({data.data(), data.size()}, LengthUnit::Words).has_value());
  EXPECT_FALSE(FelixHeader::peekPacketWords({data.data(), 1}, LengthUnit::Bytes).has_value());
}

TEST(ElinkBase, packetAndPayload) {
  const auto data = std::array{flxWord(0, 4), 0xCAFECAFEU, 0x11U, 0x22U, 0x33U};
  const ElinkBase e({data.data(), data.size()}, LengthUnit::Words);
  EXPECT_EQ(e.nwords(), 4U);
  EXPECT_EQ(e.packet().size(), 4U);
  ASSERT_EQ(e.payload().size(), 2U);
  EXPECT_EQ(e.payload()[0], 0x11U);
  EXPECT_EQ(e.payload()[1], 0x22U);
  EXPECT_EQ(e.elinkWord(), 0xCAFECAFEU);
}

ATLAS_GOOGLE_TEST_MAIN
