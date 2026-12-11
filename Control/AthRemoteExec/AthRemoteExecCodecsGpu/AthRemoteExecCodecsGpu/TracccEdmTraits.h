/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECCODECSGPU_TRACCCEDMTRAITS_H
#define ATHREMOTEEXECCODECSGPU_TRACCCEDMTRAITS_H

// clang-format off
#include <traccc/edm/silicon_cluster_collection.hpp>
#include <traccc/edm/track_container.hpp>
#include <vecmem/containers/data/vector_buffer.hpp>
// clang-format on

#include <type_traits>

namespace AthRemoteExec::Traits {

// Is @c COLL a jagged container?
template <typename COLL>
struct IsJagged : std::false_type {};

template <>
struct IsJagged<traccc::edm::silicon_cluster_collection> : std::true_type {};

template <>
struct IsJagged<traccc::edm::track_collection<traccc::default_algebra>> : std::true_type {};

// Is @c COLL a traccc track container?
template <typename COLL>
struct IsTrackContainer : std::false_type {};

template <>
struct IsTrackContainer<traccc::edm::track_container<traccc::default_algebra>> : std::true_type {};

template <typename T>
struct VectorOf {
  static_assert(std::is_trivially_copyable_v<T>);
  using buffer = vecmem::data::vector_buffer<T>;
};

// Is @c COLL a plain @c vecmem::data::vector_buffer<T>
template <typename COLL>
struct IsVector : std::false_type {};

template <typename T>
struct IsVector<VectorOf<T>> : std::true_type {};

}  // namespace AthRemoteExec::Traits

#endif  // ATHREMOTEEXECCODECSGPU_TRACCCEDMTRAITS_H
