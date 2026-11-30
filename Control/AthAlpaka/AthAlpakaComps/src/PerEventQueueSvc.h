// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef ATHALPAKACOMPS_PEREVENTQUEUESVC_H
#define ATHALPAKACOMPS_PEREVENTQUEUESVC_H

// Framework include(s).
#include "AthenaBaseComps/AthService.h"
#include "AthenaKernel/SlotSpecificObj.h"
#include "Gaudi/Property.h"

// AthAlpaka include(s).
#include "AthAlpakaInterfaces/IAlpakaQueueSvc.h"
#include "AthAlpakaInterfaces/QueueHandle.h"

// System include(s).
#include <memory>

namespace AthAlpaka {

/// Service providing Alpaka queues to (reentrant) algorithms
///
/// Provides one Alpaka queue per concurrent event slot. All algorithms
/// executing within a given event share that event slot's Alpaka queue.
class PerEventQueueSvc : public extends<AthService, IAlpakaQueueSvc> {

 public:
  // Inherit the base class's constructor(s).
  using extends::extends;

  virtual StatusCode initialize() override;

  /// Get the Alpaka queue to use
  ///
  /// @param ctx The event context for which the queue is requested
  /// @returns The queue of the event slot
  ///
  virtual const QueueHandle* queue(const EventContext& ctx) const override;

 private:
  using SlotQueues = SG::SlotSpecificObj<QueueHandle, SG::InvalidSlot::Enabled>;

  /// Device ID to allocate queues on (-1 for default)
  Gaudi::Property<int> m_deviceID{
      this, "DeviceID", -1, "ID of the device to use (-1 for default)"};

  /// Slot specific Alpaka queue(s), each created on the configured device
  std::unique_ptr<const SlotQueues> m_queues;

};  // class PerEventQueueSvc

}  // namespace AthAlpaka

#endif  // ATHALPAKACOMPS_PEREVENTQUEUESVC_H

