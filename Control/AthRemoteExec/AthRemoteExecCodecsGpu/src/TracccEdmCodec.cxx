/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include <AthRemoteExecCodecsGpu/TracccEdm.h>
#include <AthRemoteExecCodecsGpu/TracccEdmCodec.h>

namespace AthRemoteExec {

template <>
const std::string TracccEdmCodecBase<traccc::edm::measurement_collection>::s_encoding = "traccc-edm/measurements";

template <>
const std::string TracccEdmCodecBase<traccc::edm::spacepoint_collection>::s_encoding = "traccc-edm/spacepoints";

template <>
const std::string TracccEdmCodecBase<traccc::edm::seed_collection>::s_encoding = "traccc-edm/seeds";

template <>
const std::string TracccEdmCodecBase<traccc::edm::silicon_cell_collection>::s_encoding = "traccc-edm/cells";

template <>
const std::string TracccEdmCodecBase<traccc::edm::silicon_cluster_collection>::s_encoding = "traccc-edm/clusters";

template <>
const std::string TracccEdmCodecBase<traccc::edm::track_container<traccc::default_algebra>>::s_encoding =
    "traccc-edm/tracks";

template <>
const std::string TracccEdmCodecBase<Traits::VectorOf<traccc::bound_track_parameters<>>>::s_encoding =
    "traccc-edm/track-parameters";

namespace {

using FrameLength = uint64_t;

// Is @c collection an unfilled buffer, i.e. one without any elements?  For
// jagged buffers this means neither layout nor payload, for vector buffers
// no capacity, and for track containers an unfilled tracks sub-collection.
template <typename COLL>
bool isUnfilled(const typename COLL::buffer& collection) {
  if constexpr (Traits::IsTrackContainer<COLL>::value) {
    return isUnfilled<traccc::edm::track_collection<traccc::default_algebra>>(collection.tracks);
  } else if constexpr (Traits::IsJagged<COLL>::value) {
    return collection.layout().size() == 0 && collection.payload().size() == 0;
  } else if constexpr (Traits::IsVector<COLL>::value) {
    return collection.capacity() == 0;
  } else {
    return false;
  }
}

/// Decode @c data into a new @c COLL buffer
/// @return the decoded buffer, or an error.
template <typename COLL>
std::expected<std::unique_ptr<typename COLL::buffer>, std::string> decodeCollection(std::string_view data,
                                                                                    const vecmem::copy& copy,
                                                                                    vecmem::memory_resource& mr) {
  if constexpr (Traits::IsTrackContainer<COLL>::value) {
    using Tracks = traccc::edm::track_collection<traccc::default_algebra>;
    using States = traccc::edm::track_state_collection<traccc::default_algebra>;

    FrameLength tracksBytes = 0;
    if (data.size() < sizeof(tracksBytes)) {
      return std::unexpected(std::format("Track container payload ({} bytes) has no frame length", data.size()));
    }

    std::memcpy(&tracksBytes, data.data(), sizeof(tracksBytes));
    if (tracksBytes > data.size() - sizeof(tracksBytes)) {
      return std::unexpected(
          std::format("The tracks frame claims {} bytes of a {} bytes payload", tracksBytes, data.size()));
    }

    auto tracks = decodeCollection<Tracks>(data.substr(sizeof(tracksBytes), tracksBytes), copy, mr);
    if (!tracks) {
      return std::unexpected(std::move(tracks.error()));
    }

    auto states = decodeCollection<States>(data.substr(sizeof(tracksBytes) + tracksBytes), copy, mr);
    if (!states) {
      return std::unexpected(std::move(states.error()));
    }

    auto decoded = std::make_unique<typename COLL::buffer>();
    decoded->tracks = std::move(**tracks);
    decoded->states = std::move(**states);

    return decoded;
  } else if constexpr (Traits::IsJagged<COLL>::value) {
    auto sizes = TracccEdm::frameSizes(data);
    if (!sizes) {
      return std::unexpected(std::move(sizes.error()));
    }

    auto decoded = std::make_unique<typename COLL::buffer>(*sizes, mr);
    copy.setup(*decoded)->wait();
    if (auto read = TracccEdm::Jagged::fromBytes(data, *sizes, *decoded); !read) {
      return std::unexpected(std::move(read.error()));
    }

    return decoded;
  } else if constexpr (Traits::IsVector<COLL>::value) {
    auto flat = TracccEdm::frameCount(data);
    if (!flat) {
      return std::unexpected(std::move(flat.error()));
    }

    auto decoded = std::make_unique<typename COLL::buffer>(*flat, mr);
    copy.setup(*decoded)->wait();
    if (auto read = TracccEdm::Vector::fromBytes(data, *flat, *decoded); !read) {
      return std::unexpected(std::move(read.error()));
    }

    return decoded;
  } else {
    auto flat = TracccEdm::frameCount(data);
    if (!flat) {
      return std::unexpected(std::move(flat.error()));
    }

    auto decoded = std::make_unique<typename COLL::buffer>(*flat, mr);
    copy.setup(*decoded)->wait();
    if (auto read = TracccEdm::Flat::fromBytes(data, *flat, *decoded); !read) {
      return std::unexpected(std::move(read.error()));
    }

    return decoded;
  }
}

/// Encode @c collection into data bytes
/// @return the encoded data, or an error.
template <typename COLL>
std::expected<std::string, std::string> encodeCollection(const typename COLL::buffer& collection,
                                                         const vecmem::copy& copy, vecmem::memory_resource& mr) {
  if constexpr (Traits::IsTrackContainer<COLL>::value) {
    using Tracks = traccc::edm::track_collection<traccc::default_algebra>;
    using States = traccc::edm::track_state_collection<traccc::default_algebra>;

    auto tracksFrame = encodeCollection<Tracks>(collection.tracks, copy, mr);
    if (!tracksFrame) {
      return std::unexpected(std::move(tracksFrame.error()));
    }

    auto statesFrame = encodeCollection<States>(collection.states, copy, mr);
    if (!statesFrame) {
      return std::unexpected(std::move(statesFrame.error()));
    }

    std::string data;
    const FrameLength tracksBytes = tracksFrame->size();
    data.reserve(sizeof(tracksBytes) + tracksFrame->size() + statesFrame->size());
    TracccEdm::appendRaw(data, &tracksBytes, sizeof(tracksBytes));
    data.append(*tracksFrame);
    data.append(*statesFrame);

    return data;
  } else if constexpr (Traits::IsJagged<COLL>::value) {
    if (isUnfilled<COLL>(collection)) {
      return std::string(TracccEdm::countWordSize, '\0');
    }

    const auto sizes = copy.get_sizes(collection);
    typename COLL::buffer host(sizes, mr);
    copy.setup(host)->wait();
    if (!sizes.empty()) {
      copy(collection, host)->wait();
    }

    return TracccEdm::Jagged::toBytes(host, sizes);
  } else if constexpr (Traits::IsVector<COLL>::value) {
    if (isUnfilled<COLL>(collection)) {
      return std::string(TracccEdm::countWordSize, '\0');
    }

    const auto flat = copy.get_size(collection);
    typename COLL::buffer host(flat, mr);
    copy.setup(host)->wait();
    if (flat > 0) {
      copy(collection, host)->wait();
    }

    return TracccEdm::Vector::toBytes(host, static_cast<uint32_t>(flat));
  } else {
    const auto flat = copy.get_size(collection);
    typename COLL::buffer host(flat, mr);
    copy.setup(host)->wait();
    if (flat > 0) {
      copy(collection, host)->wait();
    }

    return TracccEdm::Flat::toBytes(host, static_cast<uint32_t>(flat));
  }
}

/// Element count of an encoded @c COLL payload
/// @param data the encoded payload
/// @return the element count, or zero if it cannot be determined
template <typename COLL>
size_t elementCount(std::string_view data) {
  if constexpr (Traits::IsTrackContainer<COLL>::value) {
    if (data.size() < sizeof(FrameLength)) {
      return 0;
    }

    FrameLength tracksBytes = 0;
    std::memcpy(&tracksBytes, data.data(), sizeof(FrameLength));
    return TracccEdm::frameCount(data.substr(sizeof(FrameLength), tracksBytes)).value_or(0);
  } else {
    return TracccEdm::frameCount(data).value_or(0);
  }
}

}  // namespace

template <typename COLL>
StatusCode TracccEdmCodecBase<COLL>::initializeBoundary() {
  ATH_CHECK(m_decoded.assign(key()));
  ATH_CHECK(m_encoded.assign(key()));
  ATH_CHECK(m_decoded.initialize(writingToSG()));
  ATH_CHECK(m_encoded.initialize(!writingToSG()));

  ATH_CHECK(m_hostMR.retrieve());
  ATH_CHECK(m_copy.retrieve());

  return StatusCode::SUCCESS;
}

template <typename COLL>
StatusCode TracccEdmCodecBase<COLL>::doDecode(const EventContext& ctx, IProxyDict& /*store*/,
                                              const Payload& payload) const {
  auto copy = m_copy->copy(ctx);
  auto result = decodeCollection<COLL>(payload.data, *copy, m_hostMR->mr());
  if (!result) {
    ATH_MSG_ERROR("Could not decode '{}': {}", key(), result.error());
    return StatusCode::FAILURE;
  }

  SG::WriteHandle<buffer_type> handle(m_decoded, ctx);
  ATH_CHECK(handle.record(std::move(*result)));

  ATH_MSG_DEBUG("'{}' decoded {} element(s), {} bytes", key(), elementCount<COLL>(payload.data), payload.data.size());

  return StatusCode::SUCCESS;
}

template <typename COLL>
StatusCode TracccEdmCodecBase<COLL>::doEncode(const EventContext& ctx, IProxyDict& /*store*/, Payload& payload,
                                              const std::vector<const IPayloadCodec*>& /*alsoCrossing*/,
                                              std::vector<std::string>& /*dangling*/) const {
  SG::ReadHandle<buffer_type> collection(m_encoded, ctx);
  if (!collection.isValid()) {
    ATH_MSG_ERROR("'{}' was not produced", key());
    return StatusCode::FAILURE;
  }

  auto copy = m_copy->copy(ctx);
  auto data = encodeCollection<COLL>(*collection, *copy, m_hostMR->mr());
  if (!data) {
    ATH_MSG_ERROR("Could not encode '{}': {}", key(), data.error());
    return StatusCode::FAILURE;
  }
  payload.data = std::move(*data);

  if (isUnfilled<COLL>(*collection)) {
    ATH_MSG_WARNING("'{}' is empty", key());
  }

  ATH_MSG_DEBUG("'{}' encoded {} element(s), {} bytes", key(), elementCount<COLL>(payload.data), payload.data.size());

  return StatusCode::SUCCESS;
}

template class TracccEdmCodecBase<traccc::edm::measurement_collection>;
template class TracccEdmCodecBase<traccc::edm::spacepoint_collection>;
template class TracccEdmCodecBase<traccc::edm::seed_collection>;
template class TracccEdmCodecBase<traccc::edm::silicon_cell_collection>;
template class TracccEdmCodecBase<traccc::edm::silicon_cluster_collection>;
template class TracccEdmCodecBase<traccc::edm::track_container<traccc::default_algebra>>;
template class TracccEdmCodecBase<Traits::VectorOf<traccc::bound_track_parameters<>>>;

}  // namespace AthRemoteExec
