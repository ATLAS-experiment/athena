// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef ATHALPAKAINTERFACES_ALPAKATYPES_H
#define ATHALPAKAINTERFACES_ALPAKATYPES_H

// Alpaka include(s).
#include <alpaka/alpaka.hpp>

// System include(s).
#include <cstdint>

/// @file AlpakaTypes.h
/// Alpaka types used by the AthAlpaka packages.
///
/// The backend is selected by the ALPAKA_ACC_* definitions that code linking
/// against AthAlpakaInterfacesLib (or AthAlpaka::Alpaka) receives.
/// Client code gets the native queue with
/// @c AthAlpaka::QueueHandle::get<AthAlpaka::Queue>().

namespace AthAlpaka {

/// Dimensionality of the accelerator
using Dim = ::alpaka::DimInt<1u>;
/// Index type of the accelerator
using Idx = std::uint32_t;

#if defined(ALPAKA_ACC_GPU_CUDA_ENABLED)
/// The accelerator type
using Acc = ::alpaka::AccGpuCudaRt<Dim, Idx>;
/// Property of the queues
using QueueProperty = ::alpaka::NonBlocking;
#elif defined(ALPAKA_ACC_GPU_HIP_ENABLED)
/// The accelerator type
using Acc = ::alpaka::AccGpuHipRt<Dim, Idx>;
/// Property of the queues
using QueueProperty = ::alpaka::NonBlocking;
#elif defined(ALPAKA_ACC_CPU_B_SEQ_T_THREADS_ENABLED)
/// The accelerator type
using Acc = ::alpaka::AccCpuThreads<Dim, Idx>;
/// Property of the queues
using QueueProperty = ::alpaka::Blocking;
#else
#error "No supported Alpaka backend enabled. Targets including AlpakaTypes.h must link against AthAlpakaInterfacesLib (or AthAlpaka::Alpaka)."
#endif

/// Device type of the accelerator
using Device = ::alpaka::Dev<Acc>;
/// Platform type of the accelerator
using Platform = ::alpaka::Platform<Acc>;
/// The native queue type, held by @c AthAlpaka::QueueHandle
using Queue = ::alpaka::Queue<Acc, QueueProperty>;

}  // namespace AthAlpaka

#endif  // ATHALPAKAINTERFACES_ALPAKATYPES_H
