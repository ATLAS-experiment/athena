/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include <AthRemoteExecCodecsGpu/TracccTrkParamCodec.h>

#include <StoreGate/ReadHandle.h>
#include <StoreGate/WriteHandle.h>

#include <cstdint>
#include <cstring>
#include <format>
#include <memory>
#include <type_traits>

namespace AthRemoteExec {

const std::string TracccTrkParamCodec::s_encoding = "traccc-edm/packed-trk-params";

namespace {

static_assert(std::is_trivially_copyable_v<TracccTrkParamCodec::Record>,
              "the records are sent as their bytes");

/// Record count and record size. The size makes a client and a server built
/// with different layouts of the record fail loudly instead of misreading.
struct Header {
  std::uint64_t count;
  std::uint64_t recordSize;
};

}  // namespace

std::string TracccTrkParamCodec::toBytes(const Collection& records) {
  const Header header{records.size(), sizeof(Record)};
  const std::size_t body = records.size() * sizeof(Record);
  std::string bytes;
  bytes.resize_and_overwrite(sizeof(Header) + body, [&](char* p, std::size_t n) {
    std::memcpy(p, &header, sizeof(Header));
    if (body > 0) std::memcpy(p + sizeof(Header), records.data(), body);
    return n;
  });
  return bytes;
}

std::expected<TracccTrkParamCodec::Collection, std::string> TracccTrkParamCodec::fromBytes(std::string_view data) {
  Header header{};
  if (data.size() < sizeof(Header)) {
    return std::unexpected(std::format("{} bytes, less than the header", data.size()));
  }
  std::memcpy(&header, data.data(), sizeof(Header));
  if (header.recordSize != sizeof(Record)) {
    return std::unexpected(
        std::format("records of {} bytes, this build's are {}: sender and receiver disagree on the layout",
                    header.recordSize, sizeof(Record)));
  }
  const std::size_t body = data.size() - sizeof(Header);
  if (header.count > body / sizeof(Record) || header.count * sizeof(Record) != body) {
    return std::unexpected(
        std::format("{} records claimed, {} bytes of records sent", header.count, body));
  }

  Collection records(header.count);
  if (body > 0) {
    //non-POD variable records.data() [ActsTrk::TracccTrkParam] has its memory accessed as bytes.
    //coverity[NON_POD_BYTE_ACCESS]
    std::memcpy(records.data(), data.data() + sizeof(Header), body);
  }
  return records;
}

StatusCode TracccTrkParamCodec::initializeBoundary() {
  ATH_CHECK(m_decoded.assign(key()));
  ATH_CHECK(m_encoded.assign(key()));
  ATH_CHECK(m_decoded.initialize(writingToSG()));
  ATH_CHECK(m_encoded.initialize(!writingToSG()));
  return StatusCode::SUCCESS;
}

StatusCode TracccTrkParamCodec::doDecode(const EventContext& ctx, IProxyDict& /*store*/,
                                         const Payload& payload) const {
  auto records = fromBytes(payload.data);
  if (!records) {
    ATH_MSG_ERROR("Could not decode '{}': {}", key(), records.error());
    return StatusCode::FAILURE;
  }
  const std::size_t count = records->size();

  SG::WriteHandle<Collection> handle(m_decoded, ctx);
  ATH_CHECK(handle.record(std::make_unique<Collection>(std::move(*records))));

  ATH_MSG_DEBUG("'{}' decoded {} record(s), {} bytes", key(), count, payload.data.size());
  return StatusCode::SUCCESS;
}

StatusCode TracccTrkParamCodec::doEncode(const EventContext& ctx, IProxyDict& /*store*/, Payload& payload,
                                         const std::vector<const IPayloadCodec*>& /*alsoCrossing*/,
                                         std::vector<std::string>& /*dangling*/) const {
  SG::ReadHandle<Collection> records(m_encoded, ctx);
  if (!records.isValid()) {
    ATH_MSG_ERROR("'{}' was not produced", key());
    return StatusCode::FAILURE;
  }

  payload.data = toBytes(*records);

  ATH_MSG_DEBUG("'{}' encoded {} record(s), {} bytes", key(), records->size(), payload.data.size());
  return StatusCode::SUCCESS;
}

}  // namespace AthRemoteExec
