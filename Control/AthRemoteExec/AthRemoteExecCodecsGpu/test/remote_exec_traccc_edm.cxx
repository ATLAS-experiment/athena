/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include <AthRemoteExecCodecsGpu/TracccEdm.h>

#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

// clang-format off
#include <traccc/edm/measurement_collection.hpp>
#include <traccc/edm/seed_collection.hpp>
#include <traccc/edm/silicon_cell_collection.hpp>
#include <traccc/edm/silicon_cluster_collection.hpp>
#include <traccc/edm/spacepoint_collection.hpp>
#include <traccc/edm/track_collection.hpp>
#include <traccc/edm/track_parameters.hpp>
#include <traccc/edm/track_state_collection.hpp>

#include <vecmem/containers/data/vector_buffer.hpp>
#include <vecmem/memory/host_memory_resource.hpp>
#include <vecmem/utils/copy.hpp>
// clang-format on

namespace {

std::atomic<int> s_failures{0};

void check(bool condition, const std::string& what) {
  if (!condition) {
    std::cout << std::format("FAIL: {}\n", what);
    ++s_failures;
  } else {
    std::cout << std::format("ok: {}\n", what);
  }
}

using namespace AthRemoteExec;

/// Full roundtrip for a flat collection
template <typename COLL>
void roundTrip(const std::string& name, unsigned int n) {
  vecmem::host_memory_resource mr;
  vecmem::copy copy;

  typename COLL::buffer source(n, mr);
  copy.setup(source)->wait();

  auto payload = source.payload();
  for (size_t i = 0; i < payload.size(); ++i) {
    payload.ptr()[i] = static_cast<char>((i * 7 + 3) & 0xFF);
  }

  check(source.layout().size() == 0, std::format("{}: flat collection", name));

  const auto encoded = TracccEdm::Flat::toBytes(source, n);
  check(encoded.has_value(), std::format("{}: encoded", name));
  if (!encoded) {
    std::cout << std::format("\twith error: {}\n", encoded.error());
  }
  const std::string data = encoded.value_or(std::string());

  check(data.size() == TracccEdm::countWordSize + payload.size(), std::format("{}: correct data size", name));

  const auto frame = TracccEdm::frameCount(data);
  check(frame.has_value(), std::format("{}: correct read size", name));
  check(frame == n, std::format("{}: size match", name));

  const uint32_t count = frame.value_or(n);
  typename COLL::buffer target(count, mr);
  copy.setup(target)->wait();
  const auto decoded = TracccEdm::Flat::fromBytes(data, count, target);
  check(decoded.has_value(), std::format("{}: decoded", name));
  if (!decoded) {
    std::cout << std::format("\twith error: {}\n", decoded.error());
  }

  bool same = target.payload().size() == payload.size();
  for (size_t i = 0; same && i < payload.size(); ++i) {
    same = (target.payload().ptr()[i] == payload.ptr()[i]);
  }
  check(same, std::format("{}: survives roundtrip", name));

  std::string truncated = data.substr(0, data.size() - 1);
  check(!TracccEdm::Flat::fromBytes(truncated, count, source).has_value(),
        std::format("{}: reject truncated bytes", name));
}

/// Full roundtrip for a jagged collection
template <typename COLL>
void roundTripJagged(const std::string& name, const std::vector<unsigned int>& sizes) {
  vecmem::host_memory_resource mr;
  vecmem::copy copy;

  typename COLL::buffer source(sizes, mr);
  copy.setup(source)->wait();

  auto payload = source.payload();
  for (size_t i = 0; i < payload.size(); ++i) {
    payload.ptr()[i] = static_cast<char>((i * 11 + 5) & 0xFF);
  }

  const std::vector<uint32_t> wire(sizes.begin(), sizes.end());
  const auto encoded = TracccEdm::Jagged::toBytes(source, wire);
  check(encoded.has_value(), std::format("{}: encoded", name));
  if (!encoded) {
    std::cout << std::format("\twith error: {}\n", encoded.error());
  }
  const std::string data = encoded.value_or(std::string());

  const auto readSize = TracccEdm::frameSizes(data);
  check(readSize.has_value(), std::format("{}: correct read size", name));
  if (!readSize) {
    std::cout << std::format("\twith error: {}\n", readSize.error());
  }
  const std::vector<uint32_t> decodedSizes = readSize.value_or(wire);
  check(decodedSizes == wire, std::format("{}: size match", name));

  typename COLL::buffer target(decodedSizes, mr);
  copy.setup(target)->wait();
  const auto decoded = TracccEdm::Jagged::fromBytes(data, decodedSizes, target);
  check(decoded.has_value(), std::format("{}: decoded", name));
  if (!decoded) {
    std::cout << std::format("\twith error: {}\n", decoded.error());
  }

  bool same = target.payload().size() == payload.size();
  for (size_t i = 0; same && i < payload.size(); ++i) {
    same = target.payload().ptr()[i] == payload.ptr()[i];
  }
  check(same, std::format("{}: survives roundtrip", name));

  if (!sizes.empty()) {
    check(target.layout().ptr() != source.layout().ptr(), std::format("{}: correct layout", name));
  }

  check(!TracccEdm::Jagged::fromBytes(data.substr(0, data.size() - 1), decodedSizes, source).has_value(),
        std::format("{}: reject truncated bytes", name));
}

/// Full roundtrip for a vecmem collection
template <typename T>
void roundTripVector(const std::string& name, unsigned int n) {
  vecmem::host_memory_resource mr;
  vecmem::copy copy;

  vecmem::data::vector_buffer<T> source(n, mr);
  copy.setup(source)->wait();
  auto* bytes = reinterpret_cast<unsigned char*>(source.ptr());
  for (size_t i = 0; i < n * sizeof(T); ++i) {
    bytes[i] = static_cast<unsigned char>((i * 7 + 3) & 0xFF);
  }

  const auto encoded = TracccEdm::Vector::toBytes(source, n);
  check(encoded.has_value(), std::format("{}: encoded", name));
  if (!encoded) {
    std::cout << std::format("\twith error: {}\n", encoded.error());
  }
  const std::string data = encoded.value_or(std::string());
  check(data.size() == TracccEdm::countWordSize + n * sizeof(T), std::format("{}: correct data size", name));

  const auto frame = TracccEdm::frameCount(data);
  check(frame.has_value(), std::format("{}: correct read size", name));
  check(frame == n, std::format("{}: size match", name));

  const uint32_t count = frame.value_or(n);
  vecmem::data::vector_buffer<T> target(count, mr);
  copy.setup(target)->wait();
  const auto decoded = TracccEdm::Vector::fromBytes(data, count, target);
  check(decoded.has_value(), std::format("{}: decoded", name));
  if (!decoded) {
    std::cout << std::format("\twith error: {}\n", decoded.error());
  }

  check(n == 0 || std::memcmp(target.ptr(), source.ptr(), n * sizeof(T)) == 0,
        std::format("{}: survives roundtrip", name));

  check(!TracccEdm::Vector::fromBytes(data.substr(0, data.size() - 1), count, source).has_value(),
        std::format("{}: reject truncated bytes", name));
}

}  // anonymous namespace

int main() {
  roundTrip<traccc::edm::silicon_cell_collection>("cells", 53);
  roundTrip<traccc::edm::measurement_collection>("measurements", 37);
  roundTrip<traccc::edm::spacepoint_collection>("spacepoints", 23);
  roundTrip<traccc::edm::seed_collection>("seeds", 11);
  roundTrip<traccc::edm::seed_collection>("seeds (empty)", 0);

  using Clusters = traccc::edm::silicon_cluster_collection;
  roundTripJagged<Clusters>("clusters", {3, 1, 7, 2, 1, 12, 4});
  roundTripJagged<Clusters>("clusters (one empty inner)", {5, 0, 2});
  roundTripJagged<Clusters>("clusters (empty)", {});

  using Tracks = traccc::edm::track_collection<traccc::default_algebra>;
  using States = traccc::edm::track_state_collection<traccc::default_algebra>;
  roundTripJagged<Tracks>("tracks", {9, 14, 6, 11});
  roundTripJagged<Tracks>("tracks (empty)", {});
  roundTrip<States>("track states", 40);

  roundTripVector<traccc::bound_track_parameters<>>("seed track parameters", 19);
  roundTripVector<traccc::bound_track_parameters<>>("seed track parameters (empty)", 0);
  roundTripVector<std::array<unsigned int, 6>>("seed measurement indices", 19);

  const int failures = s_failures.load();

  if (failures != 0) {
    std::cout << std::format("remote_exec_bytestream: {} check(s) failed\n", failures);
    return EXIT_FAILURE;
  }

  std::cout << "remote_exec_bytestream: all checks passed\n";
  return EXIT_SUCCESS;
}
