/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "xAODMuonRawData/versions/MmRDOAuxContainer_v1.h"

#include "xAODMuonRawData/versions/AccessorMacros.h"

namespace xAOD {

  MmRDOAuxContainer_v1::MmRDOAuxContainer_v1() : AuxContainerBase() {
    MUONRDO_COMMON_AUXVARIABLES();
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_mmPrefix, gasGap);
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_mmPrefix, channel);
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_mmPrefix, tdo);
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_mmPrefix, pdo);
    MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_mmPrefix, relBcId);
  }

}  // namespace xAOD
