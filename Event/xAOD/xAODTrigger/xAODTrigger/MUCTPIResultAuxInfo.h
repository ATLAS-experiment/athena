/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAODTRIGGER_MUCTPIRESULTAUXINFO_H
#define XAODTRIGGER_MUCTPIRESULTAUXINFO_H

// Local include(s):
#include "xAODTrigger/versions/MUCTPIResultAuxInfo_v1.h"

namespace xAOD{
   // Define the latest version of the MUCTPIResultAuxInfo class
   typedef MUCTPIResultAuxInfo_v1 MUCTPIResultAuxInfo;
}

// Set up a CLID for the class:
#include "xAODCore/CLASS_DEF.h"
CLASS_DEF( xAOD::MUCTPIResultAuxInfo , 76444500 , 1 )

#endif // XAODTRIGGER_MUCTPIRESULTAUXINFO_H