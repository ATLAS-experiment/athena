// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef ATHALPAKACOMPS_QUEUESVCADAPTORTOOL_H
#define ATHALPAKACOMPS_QUEUESVCADAPTORTOOL_H

// Framework include(s).
#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/ServiceHandle.h"

// AthAlpaka include(s).
#include "AthAlpakaInterfaces/IAlpakaQueueSvc.h"
#include "AthAlpakaInterfaces/IAlpakaQueueTool.h"
#include "AthAlpakaInterfaces/QueueHandle.h"

namespace AthAlpaka {

/// Tool exposing an Alpaka queue service as an Alpaka queue tool
///
/// Client components should ideally only use Alpaka queues through the
/// @c AthAlpaka::IAlpakaQueueTool interface. (For possible future flexibility.)
/// But, at least initially, queues will just be provided by a relatively
/// simple service.
///
/// This tool allows us to expose such services with a tool interface.
///
class QueueSvcAdaptorTool : public extends<AthAlgTool, IAlpakaQueueTool> {

 public:
  // Inherit the base class's constructor(s).
  using extends::extends;

  /// @name Function(s) inherited from @c AthAlgTool
  /// @{

  /// Initialize the tool
  virtual StatusCode initialize() override;

  /// @}

  /// @name Function(s) inherited from @c IAlpakaQueueTool
  /// @{

  /// Get the Alpaka queue to use
  ///
  /// @param ctx The event context for which the queue is requested
  /// @returns The queue provided by the service
  ///
  virtual const QueueHandle* queue(const EventContext& ctx) const override;

  /// @}

 private:
  /// Handle to the service providing the Alpaka queues
  ServiceHandle<IAlpakaQueueSvc> m_svc{
      this, "QueueSvc", "", "Service providing the 'adapted' Alpaka queues"};

};  // class QueueSvcAdaptorTool

}  // namespace AthAlpaka

#endif  // ATHALPAKACOMPS_QUEUESVCADAPTORTOOL_H

