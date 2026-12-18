/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/**
 * @brief Tests for the error/recovery policy of RobDecoderBase, using a mock decoder
 *
 * The mock decoder also shows how a system declares its own error enum.
 *
 * Mock packet format: FELIX header with length in words; the first payload word
 * selects the behaviour of the mock decoder:
 *   GOOD    -> decoded
 *   SKIP    -> throw, skip by FELIX length
 *   STOP    -> throw, stop decoding
 *   GENERIC -> throw a generic std::exception
 *   other   -> decoded, with a warning
 */

#include <AsgTesting/UnitTest.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <vector>

#include "MuonCommonByteStream/DecodeError.h"
#include "MuonCommonByteStream/ElinkBase.h"
#include "MuonCommonByteStream/RobDecoderBase.h"

namespace MockSystem {
  enum class MockError : int { BadPacket = 1, Suspicious = 2 };
  constexpr std::string_view toString(const MockError e) {
    switch (e) {
      case MockError::BadPacket: return "Bad packet";
      case MockError::Suspicious: return "Suspicious packet";
    }
    return "Undefined";
  }
  constexpr const char* errorCategoryName(MockError) { return "MockSystem"; }
  inline std::error_code make_error_code(const MockError e) { return MuonR4::bs::makeErrorCode(e); }
}  // namespace MockSystem

template <>
struct std::is_error_code_enum<MockSystem::MockError> : std::true_type {};

using namespace MuonR4::bs;
using MockSystem::MockError;

namespace {
  constexpr uint32_t GOOD = 0x600D;
  constexpr uint32_t SKIP = 0x5;
  constexpr uint32_t STOP = 0x0;
  constexpr uint32_t GENERIC = 0xE;

  class MockDecoder final : public RobDecoderBase {
   public:
    unsigned int nGood{0};

   protected:
    std::size_t minPacketWords() const override { return 3; }
    LengthUnit felixLengthUnit() const override { return LengthUnit::Words; }
    void clear() override { nGood = 0; }
    std::size_t decodePacket(std::span<const uint32_t> data) override {
      const ElinkBase elink(data, LengthUnit::Words);
      switch (elink.payload()[0]) {
        case GOOD: ++nGood; return elink.nwords();
        case SKIP: throw DecodeException(MockError::BadPacket, "skip", DecodeException::SkipPacket);
        case STOP: throw DecodeException(MockError::BadPacket, "stop", DecodeException::StopDecoding);
        case GENERIC: throw std::runtime_error("generic");
        default: addError(MockError::Suspicious, "warning", Severity::Warning); return elink.nwords();
      }
    }
  };

  void addPacket(std::vector<uint32_t>& data, const uint32_t kind, const uint16_t nwords = 3) {
    data.push_back(nwords);  // status 0, length in words
    data.push_back(0xCAFECAFE);
    data.push_back(kind);
    for (uint16_t i = 3; i < nwords; ++i) data.push_back(0);
  }
}  // namespace

TEST(RobDecoderBase, errorCategory) {
  const std::error_code code = MockError::BadPacket;
  EXPECT_STREQ(code.category().name(), "MockSystem");
  EXPECT_EQ(code.message(), "Bad packet");
  // same value, different category: different errors
  EXPECT_NE(code, std::error_code(CommonError::Unknown));
}

TEST(RobDecoderBase, allGood) {
  std::vector<uint32_t> data;
  addPacket(data, GOOD);
  addPacket(data, GOOD, 5);
  MockDecoder dec;
  dec.decode(data);
  EXPECT_EQ(dec.nGood, 2U);
  EXPECT_FALSE(dec.hasError());
  EXPECT_EQ(dec.decodedWords(), data.size());
}

TEST(RobDecoderBase, skipPacketAndContinue) {
  std::vector<uint32_t> data;
  addPacket(data, GOOD);
  addPacket(data, SKIP, 6);
  addPacket(data, GOOD);
  MockDecoder dec;
  dec.decode(data);
  EXPECT_EQ(dec.nGood, 2U);
  ASSERT_EQ(dec.errors().size(), 1U);
  EXPECT_EQ(dec.errors()[0].code, MockError::BadPacket);
  EXPECT_EQ(dec.errors()[0].wordOffset, 3U);
}

TEST(RobDecoderBase, stopDecoding) {
  std::vector<uint32_t> data;
  addPacket(data, GOOD);
  addPacket(data, STOP);
  addPacket(data, GOOD);
  MockDecoder dec;
  dec.decode(data);
  EXPECT_EQ(dec.nGood, 1U);
  ASSERT_EQ(dec.errors().size(), 1U);  // no additional "Incomplete" error after a stop
  EXPECT_EQ(dec.errors()[0].code, MockError::BadPacket);
}

TEST(RobDecoderBase, genericException) {
  std::vector<uint32_t> data;
  addPacket(data, GENERIC);
  addPacket(data, GOOD);
  MockDecoder dec;
  dec.decode(data);
  EXPECT_EQ(dec.nGood, 0U);
  ASSERT_EQ(dec.errors().size(), 1U);
  EXPECT_EQ(dec.errors()[0].code, CommonError::Unknown);
}

TEST(RobDecoderBase, felixErrorStops) {
  std::vector<uint32_t> data;
  addPacket(data, GOOD);
  data.push_back(0x00010003);  // status 1
  data.push_back(0xCAFECAFE);
  data.push_back(GOOD);
  MockDecoder dec;
  dec.decode(data);
  EXPECT_EQ(dec.nGood, 1U);
  ASSERT_EQ(dec.errors().size(), 1U);
  EXPECT_EQ(dec.errors()[0].code, CommonError::FlxStatus);
}

TEST(RobDecoderBase, incompleteAndWarnings) {
  std::vector<uint32_t> data;
  addPacket(data, 0x1234);  // -> warning
  data.push_back(0x0);      // 2 leftover words
  data.push_back(0x0);
  MockDecoder dec;
  dec.decode(data);
  EXPECT_TRUE(dec.hasWarning());
  EXPECT_TRUE(dec.hasError());
  ASSERT_EQ(dec.errors().size(), 2U);
  EXPECT_EQ(dec.errors()[0].code, MockError::Suspicious);
  EXPECT_EQ(dec.errors()[1].code, CommonError::Incomplete);
  EXPECT_EQ(dec.errors()[1].wordOffset, 3U);
}

TEST(RobDecoderBase, reusable) {
  std::vector<uint32_t> bad;
  addPacket(bad, STOP);
  std::vector<uint32_t> good;
  addPacket(good, GOOD);
  MockDecoder dec;
  dec.decode(bad);
  EXPECT_TRUE(dec.hasError());
  dec.decode(good);
  EXPECT_FALSE(dec.hasError());
  EXPECT_EQ(dec.nGood, 1U);
}

ATLAS_GOOGLE_TEST_MAIN
