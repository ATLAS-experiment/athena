/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAODTRIGGER_GLOBALCTPAUXINFO_H
#define XAODTRIGGER_GLOBALCTPAUXINFO_H

// Local include(s):
#include "xAODTrigger/versions/GlobalCTPAuxInfo_v1.h"

namespace xAOD{
   // Define the latest version of the GlobalCTPAuxInfo class
   typedef GlobalCTPAuxInfo_v1 GlobalCTPAuxInfo;
}

// Set up a CLID for the class:
#include "xAODCore/CLASS_DEF.h"
CLASS_DEF( xAOD::GlobalCTPAuxInfo , 110995504 , 1 )

#endif // XAODTRIGGER_GLOBALCTPAUXINFO_H