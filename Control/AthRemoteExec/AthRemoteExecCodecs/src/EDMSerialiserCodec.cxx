/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include <AthRemoteExecCodecs/EDMSerialiserCodec.h>

namespace AthRemoteExec {
const std::string EDMSerialiserCodec::s_encoding = "edm-serialiser";
const eformat::helper::StreamTag EDMSerialiserCodec::s_streamTag = {"debug", eformat::DEBUG_TAG, true};

StatusCode EDMSerialiserCodec::initializeBoundary() {
  ATH_CHECK(m_decoded.assign(key()));
  ATH_CHECK(m_decoded.initialize(writingToSG()));

  if (!writingToSG()) {
    ATH_CHECK(m_serialiser.retrieve());
  }

  return StatusCode::SUCCESS;
}

StatusCode EDMSerialiserCodec::doDecode(const EventContext& ctx, IProxyDict& /*store*/, const Payload& payload) const {
  if (payload.data.empty()) {
    ATH_MSG_ERROR("Empty payload; nothing to decode");
    return StatusCode::FAILURE;
  }

  if (payload.data.size() % sizeof(uint32_t) != 0) {
    ATH_MSG_ERROR("Payload size ({} bytes) is not a multiple of the word size", payload.data.size());
    return StatusCode::FAILURE;
  }

  std::vector<uint32_t> words(payload.data.size() / sizeof(std::uint32_t));
  std::memcpy(words.data(), payload.data.data(), payload.data.size());

  auto deserialised = std::make_unique<HLT::HLTResultMT>();
  deserialised->addSerialisedData(s_moduleId, words);

  SG::WriteHandle<HLT::HLTResultMT> handle(m_decoded, ctx);
  ATH_CHECK(handle.record(std::move(deserialised)));

  return StatusCode::SUCCESS;
}

StatusCode EDMSerialiserCodec::doEncode(const EventContext& ctx, IProxyDict& /*store*/, Payload& payload,
                                         const std::vector<const IPayloadCodec*>& /*alsoCrossing*/,
                                         std::vector<std::string>& /*dangling*/) const {
  HLT::HLTResultMT result;
  ATH_CHECK(result.addStreamTag(s_streamTag));
  ATH_CHECK(m_serialiser->fill(result, ctx));

  const std::vector<uint32_t>* words = nullptr;
  ATH_CHECK(result.getSerialisedData(s_moduleId, words));
  ATH_CHECK(!words->empty());

  payload.data.resize_and_overwrite(words->size() * sizeof(uint32_t), [&words](char* dest, std::size_t count) {
    std::memcpy(dest, words->data(), count);
    return count;
  });

  return StatusCode::SUCCESS;
}
}  // namespace AthRemoteExec
