/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Local include(s):
#include "xAODTrigger/versions/GlobalCTPAuxInfo_v1.h"

namespace xAOD {

  GlobalCTPAuxInfo_v1::GlobalCTPAuxInfo_v1()
    : AuxInfoBase() {

    AUX_VARIABLE(optLinkData);
  }

} // namespace xAOD
