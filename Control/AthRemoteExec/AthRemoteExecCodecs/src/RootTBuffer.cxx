/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include <AthRemoteExecCodecs/RootTBuffer.h>
#include <TBufferFile.h>
#include <TClass.h>

#include <cstring>
#include <expected>
#include <format>
#include <string>
#include <string_view>
#include <utility>

namespace AthRemoteExec::RootTBuffer {

namespace {

/// The dictionary for @c typeName, or an error explaining why it is unusable.
std::expected<TClass*, Failure> dictionaryFor(std::string_view typeName) {
  TClass* cls = TClass::GetClass(typeName.data());
  if (cls == nullptr) {
    return std::unexpected(Failure{Error::NoDictionary, std::format("No ROOT dictionary for '{}'", typeName)});
  }
  if (!cls->HasDictionary()) {
    return std::unexpected(
        Failure{Error::NoStreamer, std::format("'{}' has a TClass, but no usable dictionary", typeName)});
  }
  return cls;
}

}  // namespace

std::expected<void, Failure> canStream(std::string_view typeName) {
  if (auto dictionary = dictionaryFor(typeName); !dictionary) {
    return std::unexpected(std::move(dictionary).error());
  }

  return {};
}

std::expected<std::string, Failure> toBytes(const void* object, std::string_view typeName) {
  if (object == nullptr) {
    return std::unexpected(Failure{Error::NullObject, "Nothing to encode"});
  }

  auto dictionary = dictionaryFor(typeName);
  if (!dictionary) {
    return std::unexpected(std::move(dictionary).error());
  }

  TBufferFile buffer(TBufferFile::kWrite);
  if (buffer.WriteObjectAny(object, *dictionary) == 0) {
    return std::unexpected(
        Failure{Error::WriteFailure, std::format("Failed to write '{}' into TBufferFile", typeName)});
  }

  std::string data;
  data.resize_and_overwrite(static_cast<size_t>(buffer.Length()), [&](char* destination, size_t size) {
    std::memcpy(destination, buffer.Buffer(), size);
    return size;
  });

  return data;
}

std::expected<void*, Failure> fromBytes(std::string_view data, std::string_view typeName) {
  if (data.empty()) {
    return std::unexpected(Failure{Error::EmptyPayload, std::format("Empty payload for '{}'", typeName)});
  }

  auto dictionary = dictionaryFor(typeName);
  if (!dictionary) {
    return std::unexpected(std::move(dictionary).error());
  }

  std::string mutableCopy(data);
  TBufferFile buffer(TBufferFile::kRead, static_cast<Int_t>(mutableCopy.size()), mutableCopy.data(), false);
  buffer.InitMap();

  constexpr UInt_t byteCountMask = 0x40000000;
  constexpr size_t countWordSize = sizeof(UInt_t);
  if (mutableCopy.size() < countWordSize) {
    return std::unexpected(
        Failure{Error::BadEnvelope, std::format("Payload for '{}' is too short to hold a TBufferFile", typeName)});
  }

  UInt_t countWord = 0;
  buffer.ReadUInt(countWord);
  if ((countWord & byteCountMask) == 0) {
    return std::unexpected(Failure{
        Error::BadEnvelope, std::format("Payload for '{}' does not start with a TBufferFile byte count", typeName)});
  }

  const auto declaredSize = static_cast<size_t>(countWord & ~byteCountMask) + countWordSize;
  if (declaredSize != mutableCopy.size()) {
    return std::unexpected(
        Failure{Error::TruncatedPayload, std::format("Payload for '{}' declares {} bytes, but carries {} bytes",
                                                     typeName, declaredSize, mutableCopy.size())});
  }

  buffer.SetBufferOffset(0);
  void* object = buffer.ReadObjectAny(*dictionary);
  if (object == nullptr) {
    return std::unexpected(Failure{Error::RebuildFailure,
                                   std::format("ROOT could not rebuild '{}' from {} bytes", typeName, data.size())});
  }

  return object;
}

void destroy(void* object, std::string_view typeName) {
  if (object == nullptr) {
    return;
  }

  if (TClass* cls = TClass::GetClass(typeName.data()); cls != nullptr) {
    cls->Destructor(object);
  }
}

}  // namespace AthRemoteExec::RootTBuffer
