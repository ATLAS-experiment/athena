// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef ATHALPAKAINTERFACES_IALPAKAQUEUETOOL_H
#define ATHALPAKAINTERFACES_IALPAKAQUEUETOOL_H

// Local include(s).
#include "AthAlpakaInterfaces/IAlpakaQueueProvider.h"

// Gaudi include(s).
#include "GaudiKernel/IAlgTool.h"

namespace AthAlpaka {

/// Interface for tools providing Alpaka queues to (reentrant) algorithms
class IAlpakaQueueTool : public virtual IAlgTool, public virtual IAlpakaQueueProvider {

 public:
  /// Declare the interface ID
  DeclareInterfaceID(AthAlpaka::IAlpakaQueueTool, 1, 0);

};  // class IAlpakaQueueTool

}  // namespace AthAlpaka

#endif  // ATHALPAKAINTERFACES_IALPAKAQUEUETOOL_H
