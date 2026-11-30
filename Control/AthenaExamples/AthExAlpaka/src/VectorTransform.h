// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#ifndef ATHEXALPAKA_VECTORTRANSFORM_H
#define ATHEXALPAKA_VECTORTRANSFORM_H

// AthAlpaka include(s).
#include "AthAlpakaInterfaces/AlpakaTypes.h"

// System include(s).
#include <cstdint>

namespace AthExAlpaka {

/// @param queue The queue to enqueue the kernel into
/// @param in Device pointer to the input elements
/// @param out Device pointer to the output elements
/// @param numElements The number of elements to process
///
void vectorTransform( AthAlpaka::Queue& queue,
                      const std::uint32_t* in,
                      std::uint32_t* out,
                      AthAlpaka::Idx numElements );

}  // namespace AthExAlpaka

#endif  // ATHEXALPAKA_VECTORTRANSFORM_H
