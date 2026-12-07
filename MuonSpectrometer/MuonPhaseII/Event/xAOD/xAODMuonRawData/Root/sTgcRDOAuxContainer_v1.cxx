/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "xAODMuonRawData/versions/sTgcRDOAuxContainer_v1.h"

#include "xAODMuonRawData/versions/AccessorMacros.h"

namespace xAOD {

  sTgcRDOAuxContainer_v1::sTgcRDOAuxContainer_v1() : AuxContainerBase() {
    MUONRDO_COMMON_AUXVARIABLES();
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_stgcPrefix, gasGap);
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_stgcPrefix, channelType);
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_stgcPrefix, channel);
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_stgcPrefix, tdo);
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_stgcPrefix, pdo);
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_stgcPrefix, relBcId);
  }

}  // namespace xAOD
