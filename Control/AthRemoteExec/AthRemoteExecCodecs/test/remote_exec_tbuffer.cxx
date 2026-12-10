/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/**
 * @file test_root_tbuffer.cxx
 * @brief The RootTBuffer boundary: toBytes()/fromBytes() round trip and
 * every error path.
 *
 * Uses ROOT-provided types (TNamed, TObjString), an STL type with ROOT dictionary (std::vector<double>) and an type
 * without a dictionary (std::array<double, 42>). One corruption per Error.
 */

#include <AthRemoteExecCodecs/RootTBuffer.h>
#include <TNamed.h>
#include <TObjString.h>

#include <cstdlib>
#include <format>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "CxxUtils/checker_macros.h"
#include "CxxUtils/ubsan_suppress.h"
#include "TInterpreter.h"

// Single-threaded by construction.
ATLAS_NO_CHECK_FILE_THREAD_SAFETY;

namespace {

using AthRemoteExec::RootTBuffer::canStream;
using AthRemoteExec::RootTBuffer::destroy;
using AthRemoteExec::RootTBuffer::Error;
using AthRemoteExec::RootTBuffer::fromBytes;
using AthRemoteExec::RootTBuffer::toBytes;

int s_failures = 0;

void check(bool condition, const std::string& what) {
  if (!condition) {
    std::cout << std::format("FAIL: {}\n", what);
    ++s_failures;
  } else {
    std::cout << std::format("ok: {}\n", what);
  }
}

/// A subject object with values that are easy to assert on.
std::unique_ptr<TNamed> makeSubject() {
  return std::make_unique<TNamed>("the name", "the title");
}

}  // anonymous namespace

int main() {
  // To suppress "runtime error: load of misaligned address ... for type 'UInt_t', which requires 4 byte alignment"
  CxxUtils::ubsan_suppress([]() { TInterpreter::Instance(); });

  // -- canStream
  check(canStream("TNamed").has_value(), "canStream() accepts a dictionary-backed type");
  check(canStream("std::vector<double>").has_value(), "canStream() accepts an STL types with a dictionary");
  check(!canStream(""), "canStream() rejects an empty type name");
  {
    auto streamable = canStream("NoSuchType_42");
    check(!streamable && streamable.error().error == Error::NoDictionary &&
              streamable.error().diagnostics.contains("NoSuchType_42"),
          "canStream() rejects a misspelled type and names it");
  }
  {
    auto streamable = canStream("std::array<double, 42>");
    check(!streamable && streamable.error().error == Error::NoStreamer,
          "canStream() rejects a type with a TClass but no streamer");
  }

  // -- toBytes
  {
    auto refused = toBytes(nullptr, "TNamed");
    check(!refused && refused.error().error == Error::NullObject, "toBytes() rejects a null object");
  }
  {
    auto refused = toBytes(makeSubject().get(), "NoSuchType_42");
    check(!refused && refused.error().error == Error::NoDictionary, "toBytes() rejects an unknown type");
  }
  {
    auto refused = toBytes(makeSubject().get(), "std::array<double, 42>");
    check(!refused && refused.error().error == Error::NoStreamer, "toBytes() rejects a type without a streamer");
  }
  auto bytes = toBytes(makeSubject().get(), "TNamed");
  check(bytes.has_value() && !bytes->empty(), "toBytes() encodes a TNamed");
  if (bytes) {
    auto again = toBytes(makeSubject().get(), "TNamed");
    check(again.has_value() && *again == *bytes, "toBytes() is deterministic for equal objects");

    const TNamed different("the name", "another title");
    auto other = toBytes(&different, "TNamed");
    check(other.has_value() && *other != *bytes, "toBytes() produces different bytes for different objects");
  }

  // -- fromBytes: error paths
  {
    auto empty = fromBytes(std::string_view{}, "TNamed");
    check(!empty && empty.error().error == Error::EmptyPayload, "fromBytes() rejects an empty payload");
  }
  if (bytes) {
    {
      auto object = fromBytes(*bytes, "NoSuchType_42");
      check(!object && object.error().error == Error::NoDictionary, "fromBytes() rejects an unknown type");
    }
    {
      auto object = fromBytes(*bytes, "std::array<double, 42>");
      check(!object && object.error().error == Error::NoStreamer, "fromBytes() rejects a type without a streamer");
    }
    {
      auto object = fromBytes(std::string_view(bytes->data(), bytes->size() / 2), "TNamed");
      check(!object && object.error().error == Error::TruncatedPayload, "fromBytes() rejects a truncated payload");
    }
    {
      auto object = fromBytes("1234567890", "TNamed");
      check(!object && object.error().error == Error::BadEnvelope,
            "fromBytes() rejects a payload that doesn't come from TBuffer");
    }
    {
      // Type confusion: the bytes of one type decoded as another.
      const TObjString confusion("confusion");
      auto confusionBytes = toBytes(&confusion, "TObjString");
      check(confusionBytes.has_value(), "toBytes() encodes a TObjString");
      auto object = fromBytes(*bytes, "TObjString");  // Wrong type for bytes
      check(!object && object.error().error == Error::RebuildFailure,
            "fromBytes() rejects TNamed bytes decoded as TObjString");
    }

    // -- fromBytes: caller data immutability
    {
      std::string source = *bytes;
      const std::string snapshot = *bytes;
      auto object = fromBytes(std::string_view(source), "TNamed");
      check(source == snapshot, "fromBytes() does not modify the caller's bytes");
      if (object) {
        destroy(*object, "TNamed");
      }
    }

    // -- round trip
    {
      auto object = fromBytes(*bytes, "TNamed");
      check(object.has_value(), "fromBytes() accepts what toBytes() produced");
      if (object) {
        const auto* named = static_cast<const TNamed*>(*object);
        check(named->GetName() == std::string_view("the name") && named->GetTitle() == std::string_view("the title"),
              "Round trip TNamed name and title survive");
        destroy(*object, "TNamed");
      }
    }
    {
      const std::vector<double> numbers = {1.5, -2.5, 3.0};
      auto numbersBytes = toBytes(&numbers, "std::vector<double>");
      check(numbersBytes.has_value(), "toBytes() encodes a vector<double>");
      if (numbersBytes) {
        auto object = fromBytes(*numbersBytes, "std::vector<double>");
        check(object.has_value(), "Round trip vector<double> decodes");
        if (object) {
          const auto* back = static_cast<const std::vector<double>*>(*object);
          check(*back == numbers, "Round trip vector<double> values survive");
          destroy(*object, "std::vector<double>");
        }
      }
    }
  }

  if (s_failures != 0) {
    std::cout << std::format("test_root_tbuffer: {} check(s) failed\n", s_failures);
    return EXIT_FAILURE;
  }

  std::cout << "test_root_tbuffer: all checks passed\n";
  return EXIT_SUCCESS;
}
