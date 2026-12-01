/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ACTSGPUEVENT_TRACCCSTRIPSPACEPOINTCALIBRATIONCOLLECTION_H
#define ACTSGPUEVENT_TRACCCSTRIPSPACEPOINTCALIBRATIONCOLLECTION_H

// Framework include(s).
#include "AthenaKernel/BaseInfo.h"
#include "AthenaKernel/CLASS_DEF.h"

// Acts/traccc include(s).
#include <traccc/seeding/detail/strip_spacepoint_calibration.hpp>

// Declare identifiers for all the types.
CLASS_DEF(traccc::strip_spacepoint_calibration_collection_types::buffer,
          18270434, 1)
CLASS_DEF(traccc::strip_spacepoint_calibration_collection_types::view, 40905949,
          1)
CLASS_DEF(traccc::strip_spacepoint_calibration_collection_types::const_view,
          2045255, 1)
CLASS_DEF(traccc::strip_spacepoint_calibration_collection_types::host,
          264589408, 1)

// Declare the conversion rules for StoreGate. Unlike the SoA collections this
// is a plain VecMem vector, which has no data / const_data types.
SG_BASES(traccc::strip_spacepoint_calibration_collection_types::buffer,
         traccc::strip_spacepoint_calibration_collection_types::view);

namespace ActsTrk {

struct DeviceStripSpacePointCalibrationViewConversion
    : public SG::CopyConversion<
          traccc::strip_spacepoint_calibration_collection_types::view,
          traccc::strip_spacepoint_calibration_collection_types::const_view> {
  virtual void convert(
      const traccc::strip_spacepoint_calibration_collection_types::view& view,
      traccc::strip_spacepoint_calibration_collection_types::const_view&
          const_view) const override {
    const_view = view;
  }
};

struct DeviceStripSpacePointCalibrationBufferConversion
    : public SG::CopyConversion<
          traccc::strip_spacepoint_calibration_collection_types::buffer,
          traccc::strip_spacepoint_calibration_collection_types::const_view> {
  virtual void convert(
      const traccc::strip_spacepoint_calibration_collection_types::buffer&
          buffer,
      traccc::strip_spacepoint_calibration_collection_types::const_view&
          const_view) const override {
    const_view = buffer;
  }
};

struct DeviceStripSpacePointCalibrationHostConversion
    : public SG::CopyConversion<
          traccc::strip_spacepoint_calibration_collection_types::host,
          traccc::strip_spacepoint_calibration_collection_types::const_view> {
  virtual void convert(
      const traccc::strip_spacepoint_calibration_collection_types::host& host,
      traccc::strip_spacepoint_calibration_collection_types::const_view&
          const_view) const override {
    const_view = vecmem::get_data(host);
  }
};

}  // namespace ActsTrk

SG_ADD_COPY_CONVERSION(
    traccc::strip_spacepoint_calibration_collection_types::view,
    ActsTrk::DeviceStripSpacePointCalibrationViewConversion);
SG_ADD_COPY_CONVERSION(
    traccc::strip_spacepoint_calibration_collection_types::buffer,
    ActsTrk::DeviceStripSpacePointCalibrationBufferConversion);
SG_ADD_COPY_CONVERSION(
    traccc::strip_spacepoint_calibration_collection_types::host,
    ActsTrk::DeviceStripSpacePointCalibrationHostConversion);

#endif  // ACTSGPUEVENT_TRACCCSTRIPSPACEPOINTCALIBRATIONCOLLECTION_H
