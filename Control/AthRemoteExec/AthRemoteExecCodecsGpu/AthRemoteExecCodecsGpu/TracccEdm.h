/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECCODECSGPU_TRACCCEDM_H
#define ATHREMOTEEXECCODECSGPU_TRACCCEDM_H

#include <cstdint>
#include <cstring>
#include <expected>
#include <format>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace AthRemoteExec::TracccEdm {

inline constexpr size_t countWordSize = sizeof(uint32_t);

/// Append @c size raw bytes @c src into @c data.
inline void appendRaw(std::string& data, const void* src, size_t size) {
  if (size > 0) {
    data.append(static_cast<const char*>(src), size);
  }
}

/// Retrieve element count from @c data.
/// @return the element count, or an error.
inline std::expected<uint32_t, std::string> frameCount(std::string_view data) {
  if (data.size() < countWordSize) {
    return std::unexpected(
        std::format("Payload too small to hold count bytes ({} bytes < {} bytes)", data.size(), countWordSize));
  }

  uint32_t count = 0;
  std::memcpy(&count, data.data(), countWordSize);
  return count;
}

/// Retrieve per-element counts from @c data.
/// @return the per-element counts, or an error.
inline std::expected<std::vector<uint32_t>, std::string> frameSizes(std::string_view data) {
  return frameCount(data).and_then([data](uint32_t count) -> std::expected<std::vector<uint32_t>, std::string> {
    const size_t sizeBytes = static_cast<size_t>(count) * sizeof(uint32_t);
    if (data.size() < countWordSize + sizeBytes) {
      return std::unexpected(std::format("Jagged payload too small ({} bytes) to hold {} bytes it declares",
                                         data.size(), countWordSize + sizeBytes));
    }

    std::vector<uint32_t> sizes(count);
    if (sizeBytes > 0) {
      std::memcpy(sizes.data(), data.data() + countWordSize, sizeBytes);
    }

    return sizes;
  });
}

namespace Flat {
/// Encode @c host buffer into data bytes
/// @return the encoded data, or an error.
template <typename BUFFER>
std::expected<std::string, std::string> toBytes(const BUFFER& host, uint32_t count) {
  if (host.layout().size() != 0) {
    return std::unexpected(std::string("Cannot process jagged container as a flat one"));
  }

  const auto payload = host.payload();
  std::string data;
  data.reserve(countWordSize + payload.size());
  appendRaw(data, &count, countWordSize);
  appendRaw(data, payload.ptr(), payload.size());

  return data;
}

/// Decode @c data of size @c count into prepared @chost buffer.
/// @return success, or an error.
template <typename BUFFER>
std::expected<void, std::string> fromBytes(std::string_view data, uint32_t /*count*/, BUFFER& host) {
  if (data.size() < countWordSize) {
    return std::unexpected(
        std::format("Flat payload too small to hold count bytes ({} bytes < {} bytes)", data.size(), countWordSize));
  }

  const auto payload = host.payload();
  const size_t decodedBytes = data.size() - countWordSize;
  if (payload.size() != decodedBytes) {
    return std::unexpected(std::format("Mismatch between flat payload buffer ({} bytes) and data size ({} bytes)",
                                       payload.size(), decodedBytes));
  }
  if (decodedBytes > 0) {
    std::memcpy(payload.ptr(), data.data() + countWordSize, decodedBytes);
  }
  return {};
}
}  // namespace Flat

namespace Jagged {
/// Encode @c host buffer into data bytes as jagged container, with @c sizes elements
/// @return the encoded data, or an error.
template <typename BUFFER>
std::expected<std::string, std::string> toBytes(const BUFFER& host, const std::vector<uint32_t>& sizes) {
  const auto payload = host.payload();
  const size_t sizeBytes = sizes.size() * sizeof(uint32_t);
  const uint32_t nElements = static_cast<uint32_t>(sizes.size());

  if (payload.size() == 0 && nElements != 0) {
    return std::unexpected(std::format("Jagged payload empty, but collection has {} elements", nElements));
  }

  std::string data;
  data.reserve(countWordSize + sizeBytes + payload.size());
  appendRaw(data, &nElements, countWordSize);
  appendRaw(data, sizes.data(), sizeBytes);
  appendRaw(data, payload.ptr(), payload.size());

  return data;
}

/// Decode jagged @c data of per-element @c sizes into prepared @c host buffer.
/// @return success, or an error.
template <typename BUFFER>
std::expected<void, std::string> fromBytes(std::string_view data, const std::vector<uint32_t>& sizes, BUFFER& host) {
  const size_t sizeBytes = sizes.size() * sizeof(uint32_t);
  const size_t headerBytes = countWordSize + sizeBytes;
  if (data.size() < headerBytes) {
    return std::unexpected(
        std::format("Jagged payload too small to hold header ({} bytes < {} bytes)", data.size(), headerBytes));
  }

  const auto payload = host.payload();
  const size_t decodedBytes = data.size() - headerBytes;
  if (payload.size() != decodedBytes) {
    return std::unexpected(std::format("Mismatch between jagged payload buffer ({} bytes) and data size ({} bytes)",
                                       payload.size(), decodedBytes));
  }

  if (decodedBytes > 0) {
    std::memcpy(payload.ptr(), data.data() + headerBytes, decodedBytes);
  }

  return {};
}
}  // namespace Jagged

namespace Vector {
/// Encode @c host buffer into vecmem @c data bytes, with @c count elements
/// @return the encoded data, or an error.
template <typename BUFFER>
std::expected<std::string, std::string> toBytes(const BUFFER& host, uint32_t count) {
  using value_type = std::remove_pointer_t<typename BUFFER::pointer>;
  const size_t nBytes = count * sizeof(value_type);
  if (count > host.capacity()) {
    return std::unexpected(
        std::format("Host buffer too small ({} bytes) to hold requested data ({} bytes)", host.capacity() * sizeof(value_type), nBytes));
  }

  std::string data;
  data.reserve(countWordSize + nBytes);
  appendRaw(data, &count, countWordSize);
  appendRaw(data, host.ptr(), nBytes);

  return data;
}

/// Decode vecmem @c data into @c elements to prepared @c host buffer.
/// @return success, or an error.
template <typename BUFFER>
std::expected<void, std::string> fromBytes(std::string_view data, uint32_t count, BUFFER& host) {
  using value_type = std::remove_pointer_t<typename BUFFER::pointer>;
  if (data.size() < countWordSize) {
    return std::unexpected(
        std::format("Vecmem payload too small to hold count bytes ({} bytes < {} bytes)", data.size(), countWordSize));
  }

  const size_t decodedBytes = data.size() - countWordSize;
  const size_t declaredBytes = static_cast<size_t>(count) * sizeof(value_type);
  if (decodedBytes != declaredBytes) {
    return std::unexpected(std::format("Mismatch between vecmem payload buffer ({} bytes) and data size ({} bytes)",
                                       declaredBytes, decodedBytes));
  }

  if (count > host.capacity()) {
    return std::unexpected(std::format("Host buffer too small ({} bytes) to hold requested data ({} bytes)",
                                       host.capacity(), declaredBytes));
  }

  if (decodedBytes > 0) {
    std::memcpy(host.ptr(), data.data() + countWordSize, decodedBytes);
  }

  return {};
}
}  // namespace Vector

}  // namespace AthRemoteExec::TracccEdm

#endif  // ATHREMOTEEXECCODECSGPU_TRACCCEDM_H
