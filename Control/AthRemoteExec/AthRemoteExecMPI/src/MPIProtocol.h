/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECMPI_MPIPROTOCOL_H
#define ATHREMOTEEXECMPI_MPIPROTOCOL_H

#include <AthRemoteExecWire/Protocol.h>

#include <boost/archive/binary_iarchive.hpp>
#include <boost/archive/binary_oarchive.hpp>
#include <boost/serialization/string.hpp>
#include <boost/serialization/vector.hpp>

#include <optional>
#include <sstream>
#include <string>

namespace AthRemoteExec {

 /// Helper function to serialize/deserialize optional fields in Boost archives.
 /// The presence of the field is stored as a boolean, followed by the field itself if present.
 /// when reading, the boolean is checked first to determine if the field is present.
template <class Archive, class T>
void optionalField(Archive& ar, std::optional<T>& value) {
  bool present = value.has_value();
  ar & present; // the trick is that this works for both saving and loading: when saving, it writes the boolean; when loading, it reads it.
  if (present) {
    T item = value.value_or(T{});
    ar & item;
    if constexpr (Archive::is_loading::value) {
      value = item;
    }
  } else if constexpr (Archive::is_loading::value) {
    value.reset(); // not present, so reset the optional to empty when loading
  }
}

/// trivial helpers for types relevant for the protocol
/// these functions need to have this particular shape to be compatible with Boost serialization.
/// in particular the last argument (unsigned int) is required by Boost serialization but not used here.
template <class Archive>
void serialize(Archive& ar, Payload& value, unsigned int) {
  ar & value.key & value.encoding & value.schema & value.data;
}

template <class Archive>
void serialize(Archive& ar, EventId& value, unsigned int) {
  optionalField(ar, value.runNumber);
  optionalField(ar, value.eventNumber);
  optionalField(ar, value.lumiBlock);
  optionalField(ar, value.timeStamp);
  ar & value.timeStampNsOffset & value.bunchCrossingId;
}

template <class Archive>
void serialize(Archive& ar, ExecuteRequest& value, unsigned int) {
  ar & value.sequence & value.inputs & value.requestId & value.eventId;
}

template <class Archive>
void serialize(Archive& ar, ExecuteReply& value, unsigned int) {
  ar & value.status & value.diagnostics & value.outputs & value.requestId;
}

template <class Archive>
void serialize(Archive& ar, BoundaryInfo& value, unsigned int) {
  ar & value.key & value.encoding & value.schema;
}

template <class Archive>
void serialize(Archive& ar, SequenceInfo& value, unsigned int) {
  ar & value.name & value.inputs & value.outputs;
}

namespace MPIProtocol {

enum Tag : int {
  Hello = 1, Wake = 2, Execute = 3, Menu = 4, Close = 5, Reply = 6, Error = 7
};

namespace detail {

/// Rough serialized-size upper bounds. Payload bytes dominate the packed wire; the
/// archive's per-field overhead is a small constant. An underestimate is
/// harmless functionally (the buffer grows) - but costs realocation, an overestimate only wastes a few bytes.
inline size_t serializedSizeEstimate(const std::string& s) { return s.size() + sizeof(uint64_t); }
inline size_t serializedSizeEstimate(const Payload& p) {
  return serializedSizeEstimate(p.key) + serializedSizeEstimate(p.encoding) + serializedSizeEstimate(p.schema) +
         serializedSizeEstimate(p.data) + 32;
}
inline size_t serializedSizeEstimate(const std::vector<Payload>& v) {
  size_t n = sizeof(uint32_t);
  for (const Payload& p : v) {
    n += serializedSizeEstimate(p);
  }
  return n;
}
inline size_t serializedSizeEstimate(const ExecuteRequest& r) {
  return serializedSizeEstimate(r.sequence) + serializedSizeEstimate(r.inputs) + 48;  // + EventId, requestId
}
inline size_t serializedSizeEstimate(const ExecuteReply& r) {
  return serializedSizeEstimate(r.diagnostics) + serializedSizeEstimate(r.outputs) + 24;  // + status, requestId
}

template <class T>
std::string encodeImpl(const T& value, size_t hint) {
  // pre-reserved buffer moved into a stringbuf: writing hits the put area
  // directly (no ostringstream growth), the rvalue str() moves it back out
  std::string out;
  out.reserve(hint);
  std::stringbuf buf{std::move(out), std::ios::out | std::ios::binary};
  std::ostream stream(&buf);
  boost::archive::binary_oarchive archive(stream);
  archive << value;
  return std::move(buf).str();
}

}  // namespace detail

template <class T>
std::string encode(const T& value) {
  return detail::encodeImpl(value, 4096);
}

// Sized variants: the payload data dominates, so a cheap summation gives a
// close bound and the encoding runs without a single reallocation. 
inline std::string encode(const ExecuteRequest& value) {
  return detail::encodeImpl(value, detail::serializedSizeEstimate(value) + 128);
}
inline std::string encode(const ExecuteReply& value) {
  return detail::encodeImpl(value, detail::serializedSizeEstimate(value) + 128);
}

template <class T>
T decode(std::string&& data) {
  std::istringstream stream(std::move(data), std::ios::binary);
  boost::archive::binary_iarchive archive(stream);
  T value{};
  archive >> value;
  return value;
}

}  // namespace MPIProtocol
}  // namespace AthRemoteExec
#endif
