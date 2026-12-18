/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include <AthRemoteExecCodecsGpu/TracccTrkParamCodec.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <format>
#include <iostream>
#include <string>

namespace {

using AthRemoteExec::TracccTrkParamCodec;
using Collection = TracccTrkParamCodec::Collection;
using Record = TracccTrkParamCodec::Record;

std::atomic<int> s_failures{0};

void check(bool condition, const std::string& what) {
  if (!condition) {
    std::cout << std::format("FAIL: {}\n", what);
    ++s_failures;
  } else {
    std::cout << std::format("ok: {}\n", what);
  }
}

Collection makeRecords(unsigned int n) {
  Collection records(n);
  for (unsigned int i = 0; i < n; ++i) {
    Record& r = records[i];
    for (unsigned int j = 0; j < r.parameters.size(); ++j) {
      r.parameters[j] = 0.5f * i + j;
    }
    for (unsigned int j = 0; j < r.covariance.size(); ++j) {
      r.covariance[j] = 0.01f * (i + 1) * (j + 1);
    }
    r.timeVariance = 1.f + i;
    r.measurementIndices = {3 * i, 3 * i + 1, 3 * i + 2};
    r.hasParameters = (i % 3) != 0;
  }
  return records;
}

bool sameRecords(const Collection& a, const Collection& b) {
  if (a.size() != b.size()) {
    return false;
  }
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (a[i].parameters != b[i].parameters || a[i].covariance != b[i].covariance ||
        a[i].timeVariance != b[i].timeVariance || a[i].measurementIndices != b[i].measurementIndices ||
        a[i].hasParameters != b[i].hasParameters || a[i].surfaceLink != b[i].surfaceLink) {
      return false;
    }
  }
  return true;
}

void roundTrip(const std::string& name, unsigned int n) {
  const Collection records = makeRecords(n);
  const std::string bytes = TracccTrkParamCodec::toBytes(records);
  auto back = TracccTrkParamCodec::fromBytes(bytes);
  check(back.has_value(), std::format("{}: decodes", name));
  if (back) {
    check(sameRecords(records, *back), std::format("{}: {} records survive", name, n));
  }
}

}  // namespace

int main() {
  roundTrip("packed trk params", 17);
  roundTrip("packed trk params (empty)", 0);

  const std::string bytes = TracccTrkParamCodec::toBytes(makeRecords(4));
  check(!TracccTrkParamCodec::fromBytes(bytes.substr(0, 8)), "short header is refused");
  check(!TracccTrkParamCodec::fromBytes(bytes.substr(0, bytes.size() - 1)), "truncated records are refused");

  std::string wrongSize = bytes;
  const std::uint64_t otherSize = sizeof(Record) + 4;
  std::memcpy(wrongSize.data() + sizeof(std::uint64_t), &otherSize, sizeof(otherSize));
  check(!TracccTrkParamCodec::fromBytes(wrongSize), "a different record layout is refused");

  return s_failures == 0 ? 0 : 1;
}
