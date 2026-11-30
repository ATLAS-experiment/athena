// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#include "AlpakaExampleAlg.h"

// Local include(s).
#include "VectorTransform.h"

// AthAlpaka include(s).
#include "AthAlpakaInterfaces/AlpakaTypes.h"
#include "AthAlpakaInterfaces/QueueHandle.h"

// AthDevice include(s).
#include "AthDeviceInterfaces/IMemoryResourcesTool.h"

// VecMem include(s).
#include <vecmem/memory/unique_ptr.hpp>

// System include(s).
#include <cstdint>
#include <exception>
#include <memory>
#include <memory_resource>
#include <numeric>
#include <optional>
#include <vector>

namespace {

// The Alpaka types (accelerator, index type, queue property) must be the
// ones from AthAlpakaInterfaces/AlpakaTypes.h, which are also used to create
// the queues in AthAlpakaComps. QueueHandle::get<AthAlpaka::Queue>() returns
// nullptr if the handle holds a queue of another type.
using AthAlpaka::Dim;
using AthAlpaka::Idx;
using Data = std::uint32_t;  // Type of the array elements processed by the example

using DevHost = ::alpaka::DevCpu;
using DevAcc = AthAlpaka::Device;

// Alpaka view type aliases.
// When allocating via AthDevice::IMemoryResourcesTool (mainMR / hostMR), external
// pointers are wrapped in ViewPlainPtr so Alpaka can operate directly on PMR memory.
// BufAcc is used for native Alpaka buffer allocations (e.g. fallback).
using BufAcc = ::alpaka::Buf< DevAcc, Data, Dim, Idx >;
using ViewHost = ::alpaka::ViewPlainPtr< DevHost, Data, Dim, Idx >;  // Non-owning view (pointer + size) of a host array
using ViewAcc = ::alpaka::ViewPlainPtr< DevAcc, Data, Dim, Idx >;    // The same, for an array in device memory

}  // namespace

StatusCode AlpakaExampleAlg::initialize() {
  ATH_MSG_INFO( "Using Alpaka accelerator: {}", alpaka::getAccName< AthAlpaka::Acc >() );

  // Retrieve the Alpaka queue tool (configured in Python).
  if( !m_queueTool.empty() ) {
    ATH_CHECK( m_queueTool.retrieve() );
    ATH_MSG_INFO( "Retrieved Alpaka queue tool: {}", m_queueTool.name() );
  } else {
    ATH_MSG_INFO( "No Alpaka queue tool configured, will use local queue per execute" );
  }

  // Retrieve the memory resources tool (if configured in Python).
  // If left unconfigured, native alpaka::allocBuf is used as a fallback.
  if( !m_mrs.empty() ) {
    ATH_CHECK( m_mrs.retrieve() );
    ATH_MSG_INFO( "Retrieved memory resources tool: {}", m_mrs.name() );
  } else {
    ATH_MSG_INFO( "No memory resources tool configured, will use Alpaka default buffer allocation" );
  }

  return StatusCode::SUCCESS;
}

StatusCode AlpakaExampleAlg::execute( const EventContext& ctx ) const {
  const Idx numElements = m_nElements.value();
  if( numElements == 0 ) {
    ATH_MSG_DEBUG( "Zero elements requested; skipping execution." );
    return StatusCode::SUCCESS;
  }
  const alpaka::Vec< Dim, Idx > extent( numElements );

  // -------------------------------------------------------------------------
  // Step 1: Obtain the Alpaka execution queue.
  // -------------------------------------------------------------------------
  // In a multi-threaded Athena job, algorithms request an event-slot-aware queue
  // from AthAlpaka::IAlpakaQueueTool. The queue comes in a type-erased
  // AthAlpaka::QueueHandle, from which we take the native alpaka::Queue.
  // For standalone tests without framework services, we fall back to a local queue.
  AthAlpaka::QueueHandle localQueue;
  const AthAlpaka::QueueHandle* queueHandle = &localQueue;
  if( m_queueTool.empty() ) {
    localQueue.set( std::make_unique< AthAlpaka::Queue >( alpaka::getDevByIdx( AthAlpaka::Platform{}, 0 ) ) );
  } else {
    queueHandle = m_queueTool->queue( ctx );
    if( !queueHandle ) {
      ATH_MSG_ERROR( "Failed to obtain Alpaka queue from queue tool" );
      return StatusCode::FAILURE;
    }
  }
  AthAlpaka::Queue* queuePtr = queueHandle->get< AthAlpaka::Queue >();
  if( !queuePtr ) {
    ATH_MSG_ERROR( "The Alpaka queue from the queue tool is of an unexpected type" );
    return StatusCode::FAILURE;
  }
  AthAlpaka::Queue& queue = *queuePtr;

  // All device memory needs to be on the device of the queue.
  const auto devAcc = alpaka::getDev( queue );

  // -------------------------------------------------------------------------
  // Step 2: Prepare host input and output buffers.
  // -------------------------------------------------------------------------
  // Allocate the host arrays with the host memory resource of the memory
  // resources tool, if there is one. With a GPU backend this is pinned memory,
  // which the GPU can copy to and from directly and asynchronously.
  const auto devHost = alpaka::getDevByIdx( alpaka::PlatformCpu{}, 0 );

  std::pmr::memory_resource* hostMR = m_mrs.empty() ? nullptr : m_mrs->hostMR();
  if( !hostMR ) {
    hostMR = std::pmr::get_default_resource();
  }
  std::pmr::vector< Data > hostIn( numElements, hostMR );
  std::pmr::vector< Data > hostOut( numElements, hostMR );
  std::iota( hostIn.begin(), hostIn.end(), Data{0} );

  ViewHost hostInView( hostIn.data(), devHost, extent );
  ViewHost hostOutView( hostOut.data(), devHost, extent );

  // -------------------------------------------------------------------------
  // Step 3: Allocate device memory.
  // -------------------------------------------------------------------------
  // Allocate one input and one output array in device memory. In both cases
  // the memory is freed automatically when execute() returns.
  vecmem::unique_alloc_ptr< Data[] > vecmemIn, vecmemOut;
  std::optional< BufAcc > alpakaIn, alpakaOut;
  Data* devIn = nullptr;
  Data* devOut = nullptr;
  if( !m_mrs.empty() ) {
    // Normal case: take the memory from the device memory resource of the
    // memory resources tool. vecmem::make_unique_alloc returns a unique_ptr
    // that gives the memory back to that resource when it is destroyed.
    vecmemIn = vecmem::make_unique_alloc< Data[] >( m_mrs->mainMR(), numElements );
    vecmemOut = vecmem::make_unique_alloc< Data[] >( m_mrs->mainMR(), numElements );
    devIn = vecmemIn.get();
    devOut = vecmemOut.get();
  } else {
    // No memory resources tool configured (e.g. a standalone test): let Alpaka
    // allocate the arrays itself on the device of the queue. The Alpaka
    // buffers own their memory and free it when they are destroyed.
    alpakaIn.emplace( alpaka::allocBuf< Data, Idx >( devAcc, extent ) );
    alpakaOut.emplace( alpaka::allocBuf< Data, Idx >( devAcc, extent ) );
    devIn = std::data( *alpakaIn );
    devOut = std::data( *alpakaOut );
  }

  // Wrap the device arrays in Alpaka views, so that alpaka::memcpy can use them.
  ViewAcc devInView( devIn, devAcc, extent );
  ViewAcc devOutView( devOut, devAcc, extent );

  // Steps 4-6 put work into the queue, which runs it in order. With a GPU
  // backend each call only queues the work and returns immediately; with the
  // CPU backend (blocking queue) each call finishes the work before it
  // returns. If anything throws, we wait for the queue before returning, so
  // that the arrays are not freed while a copy or the kernel still uses them.
  try {

    // -----------------------------------------------------------------------
    // Step 4: Copy the input from the host to the device.
    // -----------------------------------------------------------------------
    // With the CPU backend both arrays are in host memory, so this is a plain
    // host copy. It is kept so that the code is the same for every backend.
    alpaka::memcpy( queue, devInView, hostInView );

    // -----------------------------------------------------------------------
    // Step 5: Run the kernel.
    // -----------------------------------------------------------------------
    // The kernel and its launch are in VectorTransform.cxx, the only file of
    // the package that is compiled with nvcc/hipcc in a GPU build.
    AthExAlpaka::vectorTransform( queue, devIn, devOut, numElements );

    // -----------------------------------------------------------------------
    // Step 6: Copy the output from the device back to the host.
    // -----------------------------------------------------------------------
    alpaka::memcpy( queue, hostOutView, devOutView );

    // -----------------------------------------------------------------------
    // Step 7: Wait for the queue.
    // -----------------------------------------------------------------------
    // Wait until the copies and the kernel are done, before the output is read
    // on the host and the arrays are freed. This blocks the thread, so it can't
    // run other algorithms while waiting. (AthAsynchronousAlgorithm would let
    // the algorithm pause instead.)
    queueHandle->synchronize();

  } catch( const std::exception& e ) {
    try {
      queueHandle->synchronize();
    } catch( const std::exception& waitError ) {
      ATH_MSG_ERROR( "Failed to wait for the Alpaka queue: {}", waitError.what() );
    }
    ATH_MSG_ERROR( "Alpaka processing failed: {}", e.what() );
    return StatusCode::FAILURE;
  }

  // -------------------------------------------------------------------------
  // Step 8: Validate results on host.
  // -------------------------------------------------------------------------
  bool success = true;
  for( Idx i = 0; i < numElements; ++i ) {
    const Data expected = static_cast< Data >( i * 2 + 1 );
    const Data actual = hostOut[i];
    if( i < 10 ) {
      ATH_MSG_DEBUG( "    in[{}] = {} -> out[{}] = {} (expected {})", i, hostIn[i], i, actual, expected );
    }
    if( actual != expected ) {
      ATH_MSG_ERROR( "Mismatch at element {}: actual={} expected={}",
                     i, actual, expected );
      success = false;
    }
  }

  ATH_MSG_INFO( "Alpaka kernel execution with {} elements: {}",
                numElements, success ? "VALIDATED" : "FAILED" );
  return success ? StatusCode::SUCCESS : StatusCode::FAILURE;
}
