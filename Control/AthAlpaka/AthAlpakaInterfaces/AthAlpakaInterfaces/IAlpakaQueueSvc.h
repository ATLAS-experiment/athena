// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef ATHALPAKAINTERFACES_IALPAKAQUEUESVC_H
#define ATHALPAKAINTERFACES_IALPAKAQUEUESVC_H

// Local include(s).
#include "AthAlpakaInterfaces/IAlpakaQueueProvider.h"

// Gaudi include(s).
#include "GaudiKernel/IService.h"

namespace AthAlpaka {

/// Interface for services providing Alpaka queues to (reentrant) algorithms
class IAlpakaQueueSvc : public virtual IService, public virtual IAlpakaQueueProvider {

 public:
  /// Declare the interface ID
  DeclareInterfaceID(AthAlpaka::IAlpakaQueueSvc, 1, 0);

};  // class IAlpakaQueueSvc

}  // namespace AthAlpaka

#endif  // ATHALPAKAINTERFACES_IALPAKAQUEUESVC_H

