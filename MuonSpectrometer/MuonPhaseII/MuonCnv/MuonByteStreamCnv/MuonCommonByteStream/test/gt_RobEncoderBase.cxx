/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/**
 * @brief Tests of the encoding side: BitWriter, FelixHeader::encode, RobEncoderBase and makeRobFragment
 *
 * The round-trip tests encode with a mock system encoder, wrap the ROD data in a ROB
 * fragment and decode it with the matching mock decoder (the pattern to follow for the
 * round-trip tests of the systems).
 *
 * Mock packet format: FELIX header (length in bytes), then a 16-bit packet id, a 16-bit
 * number of values and the values (12 bits each). The payload is a whole number of bytes,
 * so that the swROD-like zero padding of the last word is exercised.
 */

#include <AsgTesting/UnitTest.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <map>
#include <stdexcept>
#include <vector>

#include "eformat/eformat.h"

#include "MuonCommonByteStream/BitReader.h"
#include "MuonCommonByteStream/BitWriter.h"
#include "MuonCommonByteStream/ElinkBase.h"
#include "MuonCommonByteStream/FelixHeader.h"
#include "MuonCommonByteStream/RobDecoderBase.h"
#include "MuonCommonByteStream/RobEncoderBase.h"
#include "MuonCommonByteStream/RobFragmentBuilder.h"

using namespace MuonR4::bs;

namespace {

  constexpr std::size_t s_idBits = 16;
  constexpr std::size_t s_countBits = 16;
  constexpr std::size_t s_valueBits = 12;

  struct MockPacket {
    uint32_t elinkWord{};
    uint16_t id{};
    std::vector<uint16_t> values;
    bool operator==(const MockPacket&) const = default;
  };

  /// mock encoder: input = packets per ROD
  class MockEncoder final : public RobEncoderBase {
   public:
    std::map<uint32_t, std::vector<MockPacket>> input;
    void clearInput() override { input.clear(); }

   protected:
    LengthUnit felixLengthUnit() const override { return LengthUnit::Bytes; }
    void encodePackets(const uint32_t rodSourceId) override {
      const auto it = input.find(rodSourceId);
      if (it == input.end()) return;  // empty ROD
      for (const MockPacket& p : it->second) {
        BitWriter w;
        w.write(p.id, s_idBits);
        w.write(p.values.size(), s_countBits);
        for (const uint16_t v : p.values) w.write(v, s_valueBits);
        w.padTo(8);
        addPacket(p.elinkWord, w);
      }
    }
  };

  /// mock decoder of the same format
  class MockDecoder final : public RobDecoderBase {
   public:
    std::vector<MockPacket> packets;

   protected:
    std::size_t minPacketWords() const override { return 3; }
    LengthUnit felixLengthUnit() const override { return LengthUnit::Bytes; }
    void clear() override { packets.clear(); }
    std::size_t decodePacket(const std::span<const uint32_t> data) override {
      const ElinkBase elink(data, LengthUnit::Bytes);
      BitReader r(elink.payload());
      MockPacket& p = packets.emplace_back();
      p.elinkWord = elink.elinkWord();
      p.id = r.read<uint16_t>(s_idBits);
      const uint16_t n = r.read<uint16_t>(s_countBits);
      for (uint16_t i = 0; i < n; ++i) p.values.push_back(r.read<uint16_t>(s_valueBits));
      return elink.nwords();
    }
  };

}  // namespace

// ----------------------------------------------------------------------------- BitWriter

TEST(BitWriter, roundTripWithBitReader) {
  BitWriter w;
  w.write(0x1, 1);
  w.write(0x2A, 7);
  w.write(0xABC, 12);
  w.write(0x123456789ULL, 36);  // across words
  w.write(0xFFFFFFFFU, 32);     // unaligned full word
  w.write(0x0123456789ABCDEFULL, 64);
  EXPECT_EQ(w.position(), 1U + 7 + 12 + 36 + 32 + 64);
  EXPECT_EQ(w.words().size(), (w.position() + 31) / 32);

  BitReader r(w.data());
  EXPECT_EQ(r.read(1), 0x1U);
  EXPECT_EQ(r.read(7), 0x2AU);
  EXPECT_EQ(r.read(12), 0xABCU);
  EXPECT_EQ(r.read<uint64_t>(36), 0x123456789ULL);
  EXPECT_EQ(r.read(32), 0xFFFFFFFFU);
  EXPECT_EQ(r.read<uint64_t>(64), 0x0123456789ABCDEFULL);
  // the rest of the last word is zero padding
  EXPECT_EQ(r.read(r.bitsLeft()), 0U);
}

TEST(BitWriter, msbFirstLayout) {
  BitWriter w;
  w.write(0xA, 4);
  w.write(0x0, 12);
  w.write(0xBEEF, 16);
  ASSERT_EQ(w.words().size(), 1U);
  EXPECT_EQ(w.words()[0], 0xA000BEEFU);
}

TEST(BitWriter, paddingAndWords) {
  BitWriter w;
  w.write(0x3, 2);
  w.padTo(8);
  EXPECT_EQ(w.position(), 8U);
  w.padTo();
  EXPECT_EQ(w.position(), 32U);
  w.padTo();  // already aligned: no-op
  EXPECT_EQ(w.position(), 32U);
  const std::vector<uint32_t> words{0x11111111, 0x22222222};
  w.writeWords(words);
  w.write(0x1, 4);
  w.writeWords(words);  // unaligned path
  BitReader r(w.data());
  EXPECT_EQ(r.read(32), 0xC0000000U);
  EXPECT_EQ(r.read(32), 0x11111111U);
  EXPECT_EQ(r.read(32), 0x22222222U);
  EXPECT_EQ(r.read(4), 0x1U);
  EXPECT_EQ(r.read(32), 0x11111111U);
  EXPECT_EQ(r.read(32), 0x22222222U);
}

TEST(BitWriter, invalidInput) {
  BitWriter w;
  EXPECT_THROW(w.write(0x10, 4), std::invalid_argument);  // does not fit
  EXPECT_THROW(w.write(0, 65), std::invalid_argument);
  EXPECT_EQ(w.position(), 0U);
  EXPECT_NO_THROW(w.write(0, 0));
}

// ----------------------------------------------------------------------------- FelixHeader::encode

TEST(FelixHeaderEncode, bytes) {
  // 16-bit payload (e.g. a VMM null packet): 10 bytes in total, 3 words
  const auto header = FelixHeader::encode(0xCAFE0001, 16, LengthUnit::Bytes);
  EXPECT_EQ(header[0], 10U);
  EXPECT_EQ(header[1], 0xCAFE0001U);
  const std::vector<uint32_t> packet{header[0], header[1], 0xABCD0000};
  const FelixHeader decoded(packet, LengthUnit::Bytes);
  EXPECT_EQ(decoded.packetBytes(), 10U);
  EXPECT_EQ(decoded.packetWords(), 3U);
  EXPECT_EQ(decoded.elinkWord(), 0xCAFE0001U);
}

TEST(FelixHeaderEncode, wordsAndStatus) {
  const auto header = FelixHeader::encode(0x1234, 64, LengthUnit::Words, 0x8);
  EXPECT_EQ(header[0], (0x8U << 16) | 4U);
  // a non-zero status is reported by the decoder
  const std::vector<uint32_t> packet{header[0], header[1], 0, 0};
  EXPECT_THROW({ const FelixHeader decoded(packet, LengthUnit::Words); }, DecodeException);
}

TEST(FelixHeaderEncode, invalid) {
  EXPECT_THROW(FelixHeader::encode(0, 12, LengthUnit::Bytes), std::invalid_argument);  // not whole bytes
  EXPECT_THROW(FelixHeader::encode(0, 16, LengthUnit::Words), std::invalid_argument);  // not whole words
  EXPECT_THROW(FelixHeader::encode(0, 8 * 0x10000, LengthUnit::Bytes), std::invalid_argument);  // length overflow
}

// ----------------------------------------------------------------------------- RobEncoderBase

TEST(RobEncoderBase, emptyRods) {
  MockEncoder enc;
  enc.input[0x6B0010] = {{0xE1, 7, {1, 2, 3}}};
  const std::vector<uint32_t> ids{0x6B0010, 0x6B0011};
  const auto rods = enc.encode(ids);
  ASSERT_EQ(rods.size(), 2U);
  EXPECT_FALSE(rods.at(0x6B0010).empty());
  EXPECT_TRUE(rods.at(0x6B0011).empty());  // ROD without data is still produced
  const std::vector<uint32_t> duplicated{0x6B0010, 0x6B0010};
  EXPECT_THROW(enc.encode(duplicated), std::invalid_argument);
}

TEST(RobEncoderBase, appendsToExistingData) {
  MockEncoder enc;
  enc.input[1] = {{0xE1, 7, {}}};
  std::vector<uint32_t> rodData{0xDEAD};
  const std::size_t n = enc.encode(1, rodData);
  EXPECT_EQ(n, 3U);  // header + 4 bytes of payload
  EXPECT_EQ(rodData.size(), 4U);
  EXPECT_EQ(rodData[0], 0xDEADU);
}

TEST(RobEncoderBase, roundTripThroughRobFragment) {
  const uint32_t sourceId = 0x6B0012;
  MockEncoder enc;
  // payload sizes 32+3*12 = 68 -> 72 bits (9 bytes, last word padded), 32 bits, 32+12 = 44 -> 48 bits
  enc.input[sourceId] = {{0xE1, 7, {1, 2, 0xFFF}}, {0xE2, 8, {}}, {0xE3, 9, {0xABC}}};

  const RodHeaderInfo info{.runNumber = 123456, .l1Id = 42, .bcId = 1234, .l1TriggerType = 0x81, .detEvType = 0,
                           .rodMinorVersion = 3, .robMinorVersion = 0};
  std::vector<uint32_t> rodData;
  enc.encode(sourceId, rodData);
  const std::vector<uint32_t> robWords = makeRobFragment(sourceId, rodData, info);

  const eformat::read::ROBFragment rob(robWords.data());
  ASSERT_TRUE(rob.check_noex());
  EXPECT_EQ(rob.rob_source_id(), sourceId);
  EXPECT_EQ(rob.rod_source_id(), sourceId);
  EXPECT_EQ(rob.rod_run_no(), info.runNumber);
  EXPECT_EQ(rob.rod_lvl1_id(), info.l1Id);
  EXPECT_EQ(rob.rod_bc_id(), info.bcId);
  EXPECT_EQ(rob.rod_lvl1_trigger_type(), info.l1TriggerType);
  EXPECT_EQ(rob.rod_version() & 0xFFFF, info.rodMinorVersion);
  EXPECT_EQ(rob.rod_status_position(), eformat::STATUS_BACK);
  ASSERT_EQ(rob.rod_ndata(), rodData.size());

  MockDecoder dec;
  dec.decode(rob);
  EXPECT_FALSE(dec.hasError());
  EXPECT_EQ(dec.decodedWords(), rodData.size());
  EXPECT_EQ(dec.packets, enc.input[sourceId]);
}

TEST(RobEncoderBase, emptyRobFragment) {
  const std::vector<uint32_t> robWords = makeRobFragment(0x6B0013, {});
  const eformat::read::ROBFragment rob(robWords.data());
  ASSERT_TRUE(rob.check_noex());
  EXPECT_EQ(rob.rod_ndata(), 0U);
  MockDecoder dec;
  dec.decode(rob);
  EXPECT_FALSE(dec.hasError());
  EXPECT_TRUE(dec.packets.empty());
}

ATLAS_GOOGLE_TEST_MAIN
