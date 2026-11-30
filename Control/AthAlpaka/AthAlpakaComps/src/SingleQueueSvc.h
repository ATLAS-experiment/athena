// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef ATHALPAKACOMPS_SINGLEQUEUESVC_H
#define ATHALPAKACOMPS_SINGLEQUEUESVC_H

// Framework include(s).
#include "AthenaBaseComps/AthService.h"
#include "Gaudi/Property.h"

// AthAlpaka include(s).
#include "AthAlpakaInterfaces/IAlpakaQueueSvc.h"
#include "AthAlpakaInterfaces/QueueHandle.h"

namespace AthAlpaka {

/// Service providing a single job-wide Alpaka queue
///
/// One Alpaka queue shared across all events and components.
/// Useful for debugging, strictly serialized execution, or simple single-queue workflows.
class SingleQueueSvc : public extends<AthService, IAlpakaQueueSvc> {

 public:
  using extends::extends;

  virtual StatusCode initialize() override;

  /// @param ctx The event context for which the queue is requested
  /// @returns The job-wide queue
  ///
  virtual const QueueHandle* queue(const EventContext& ctx) const override;

 private:
  // Single Alpaka queue
  QueueHandle m_queue;

  // Device ID to use
  Gaudi::Property<int> m_deviceID{
      this, "DeviceID", -1, "ID of the device to use (-1 for default)"};

};  // class SingleQueueSvc

}  // namespace AthAlpaka

#endif  // ATHALPAKACOMPS_SINGLEQUEUESVC_H

