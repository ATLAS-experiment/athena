// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef ATHALPAKAINTERFACES_IALPAKAQUEUEPROVIDER_H
#define ATHALPAKAINTERFACES_IALPAKAQUEUEPROVIDER_H

// Gaudi include(s).
#include "GaudiKernel/EventContext.h"

// Local include(s).
#include "AthAlpakaInterfaces/QueueHandle.h"

namespace AthAlpaka {

/// Interface for components providing Alpaka queues to (reentrant) algorithms
class IAlpakaQueueProvider {

 public:
  /// Destructor
  virtual ~IAlpakaQueueProvider() = default;

  /// Return the Alpaka execution queue for the given event context.
  /// In AthenaMT, each concurrent event slot receives an independent Alpaka queue.
  ///
  /// @param ctx The event context giving the active slot
  /// @return The slot's queue. It belongs to the providing service, and stays
  ///         valid as long as that service exists.
  virtual const QueueHandle* queue(const EventContext& ctx) const = 0;

};  // class IAlpakaQueueProvider

}  // namespace AthAlpaka

#endif  // ATHALPAKAINTERFACES_IALPAKAQUEUEPROVIDER_H
