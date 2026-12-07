/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAODGLOBALCTP_H
#define XAODGLOBALCTP_H

// Local include(s):
#include "xAODTrigger/versions/GlobalCTP_v1.h"

// Namespace holding all the xAOD EDM classes
namespace xAOD{
  /// Define the latest version of the GlobalCTP class
  typedef GlobalCTP_v1 GlobalCTP;
}

#include "xAODCore/CLASS_DEF.h"
CLASS_DEF( xAOD::GlobalCTP , 58006491 , 1 )

#endif // XAODGLOBALCTP_H
