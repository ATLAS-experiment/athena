/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "xAODMuonRawData/versions/MuonRobHeaderAuxContainer_v1.h"

#include "xAODMuonRawData/versions/AccessorMacros.h"

namespace xAOD {

  MuonRobHeaderAuxContainer_v1::MuonRobHeaderAuxContainer_v1() : AuxContainerBase() {
    using MuonRawDataDetail::s_robHeaderPrefix;
    MUONRDO_AUXVARIABLE(s_robHeaderPrefix, sourceId);
    MUONRDO_AUXVARIABLE(s_robHeaderPrefix, technology);
    MUONRDO_AUXVARIABLE(s_robHeaderPrefix, l1Id);
    MUONRDO_AUXVARIABLE(s_robHeaderPrefix, bcId);
    MUONRDO_AUXVARIABLE(s_robHeaderPrefix, robStatus);
    MUONRDO_AUXVARIABLE(s_robHeaderPrefix, rodStatus);
    MUONRDO_AUXVARIABLE(s_robHeaderPrefix, nRDOs);
    MUONRDO_AUXVARIABLE(s_robHeaderPrefix, flags);
  }

}  // namespace xAOD
