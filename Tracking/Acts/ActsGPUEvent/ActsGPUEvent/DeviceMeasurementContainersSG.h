/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ACTSGPUEVENT_DEVICEMEASUREMENTCONTAINERSSG_H
#define ACTSGPUEVENT_DEVICEMEASUREMENTCONTAINERSSG_H

// StoreGate declarations for the containers of DeviceMeasurementContainers.h,
// so that their buffers can be recorded in the event store, e.g. to send them
// to another job instead of converting them to xAOD where they were made. Kept
// apart from the type definitions, which CUDA code includes as well.

// Framework include(s).
#include "AthenaKernel/CLASS_DEF.h"

// Local include(s).
#include "ActsGPUEvent/DeviceMeasurementContainers.h"
#include "ActsGPUEvent/VecMemSoASGHelpers.h"

// Declare identifiers for all the types.
CLASS_DEF(ActsTrk::DevicePixelMeasurementContainer::buffer, 1244093713, 1)
CLASS_DEF(ActsTrk::DevicePixelMeasurementContainer::data, 1165626609, 1)
CLASS_DEF(ActsTrk::DevicePixelMeasurementContainer::const_data, 1095255431, 1)
CLASS_DEF(ActsTrk::DevicePixelMeasurementContainer::view, 1282698702, 1)
CLASS_DEF(ActsTrk::DevicePixelMeasurementContainer::const_view, 1148719560, 1)
CLASS_DEF(ActsTrk::DevicePixelMeasurementContainer::host, 1154313651, 1)

CLASS_DEF(ActsTrk::DeviceStripMeasurementContainer::buffer, 1249864939, 1)
CLASS_DEF(ActsTrk::DeviceStripMeasurementContainer::data, 1275879583, 1)
CLASS_DEF(ActsTrk::DeviceStripMeasurementContainer::const_data, 1188765861, 1)
CLASS_DEF(ActsTrk::DeviceStripMeasurementContainer::view, 1125887268, 1)
CLASS_DEF(ActsTrk::DeviceStripMeasurementContainer::const_view, 1317533406, 1)
CLASS_DEF(ActsTrk::DeviceStripMeasurementContainer::host, 1194609401, 1)

// Declare all conversion rules for StoreGate.
SG_ADD_VECMEM_SOA_CONVERSIONS(ActsTrk::DevicePixelMeasurementContainer,
                              PixelMeasurementContainer);
SG_ADD_VECMEM_SOA_CONVERSIONS(ActsTrk::DeviceStripMeasurementContainer,
                              StripMeasurementContainer);

#endif  // ACTSGPUEVENT_DEVICEMEASUREMENTCONTAINERSSG_H
