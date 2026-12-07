/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_MMRDOCONTAINER_H
#define XAODMUONRAWDATA_MMRDOCONTAINER_H

#include "xAODMuonRawData/MmRDO.h"
#include "xAODMuonRawData/MuonRDOContainer.h"

namespace xAOD {
  using MmRDOContainer_v1 = DataVector<MmRDO_v1>;
  using MmRDOContainer = MmRDOContainer_v1;
}  // namespace xAOD

CLASS_DEF(xAOD::MmRDOContainer, 1182813856, 1)

#endif
