// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

// Local include(s).
#include "VectorTransform.h"

namespace {

//! Example Alpaka kernel: compute y[i] = 2 * x[i] + 1
struct VectorTransformKernel {
  template < typename TAcc, typename TElem, typename TIdx >
  ALPAKA_FN_ACC auto operator()(
      TAcc const& acc,
      TElem const* const in,
      TElem* const out,
      TIdx const numElements ) const -> void {
    for( auto i : alpaka::uniformElements( acc, numElements ) ) {
      out[i] = in[i] * 2 + 1;
    }
  }
};

}  // namespace

namespace AthExAlpaka {

void vectorTransform( AthAlpaka::Queue& queue,
                      const std::uint32_t* in,
                      std::uint32_t* out,
                      AthAlpaka::Idx numElements ) {

  if( numElements == 0 ) {
    return;
  }

  // Query Alpaka for a valid work division (block and grid dimensions)
  // suited to the queue's device, create a task kernel, and enqueue it.
  VectorTransformKernel kernel;
  const AthAlpaka::Idx elementsPerThread = 1u;
  const alpaka::Vec< AthAlpaka::Dim, AthAlpaka::Idx > extent( numElements );
  alpaka::KernelCfg< AthAlpaka::Acc > const kernelCfg = {
      extent, elementsPerThread };
  auto const workDiv = alpaka::getValidWorkDiv(
      kernelCfg, alpaka::getDev( queue ), kernel,
      in, out, numElements );

  auto const taskKernel = alpaka::createTaskKernel< AthAlpaka::Acc >(
      workDiv, kernel, in, out, numElements );

  alpaka::enqueue( queue, taskKernel );
}

}  // namespace AthExAlpaka
