/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECCODECS_ROOTTBUFFER_H
#define ATHREMOTEEXECCODECS_ROOTTBUFFER_H

/**
 * @file RootTBuffer.h
 * @brief Serialise a dictionary-backed ROOT object into/from bytes.
 *
 * The method is based on TBuffer, similar to what TrigSerializeResult is using.
 */

#include <expected>
#include <string>
#include <string_view>

namespace AthRemoteExec::RootTBuffer {

/// Why @c canStream, @c toBytes or @c fromBytes failed. Meant for test assertions;
enum class Error {
  NoDictionary,      // canStream: the type name has no TClass (library not loaded, or misspelled)
  NoStreamer,        // canStream: the type has a TClass but no usable dictionary
  NullObject,        // toBytes: no object to encode
  WriteFailure,      // toBytes: failed to write into TBufferWrite
  EmptyPayload,      // fromBytes: zero bytes received
  BadEnvelope,       // fromBytes: payload does not start with a TBuffer byte count
  TruncatedPayload,  // fromBytes: declared size differs from received size
  RebuildFailure,    // fromBytes: ROOT could not rebuild the object
};

struct Failure {
  Error error = Error::NoDictionary;
  std::string diagnostics;  ///< human-readable specifics, for log messages
};

/// Can @c typeName be streamed via TBuffer. On failure the error explains why.
[[nodiscard]] std::expected<void, Failure> canStream(std::string_view typeName);

/// Serialise @c object, which must be of type @c typeName.
/// @return the encoded bytes, or an error explaining the failure.
[[nodiscard]] std::expected<std::string, Failure> toBytes(const void* object, std::string_view typeName);

/// Rebuild an object of type @c typeName from @c data.
/// @return the new object, owned by the caller (free it with destroy()), or an error explaining the failure.
[[nodiscard]] std::expected<void*, Failure> fromBytes(std::string_view data, std::string_view typeName);

/// Destroy an object returned by fromBytes(). Silently does nothing if @c typeName has no dictionary.
void destroy(void* object, std::string_view typeName);

}  // namespace AthRemoteExec::RootTBuffer

#endif  // ATHREMOTEEXECCODECS_ROOTTBUFFER_H
