/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_STGCRDOCONTAINER_H
#define XAODMUONRAWDATA_STGCRDOCONTAINER_H

#include "xAODMuonRawData/MuonRDOContainer.h"
#include "xAODMuonRawData/sTgcRDO.h"

namespace xAOD {
  using sTgcRDOContainer_v1 = DataVector<sTgcRDO_v1>;
  using sTgcRDOContainer = sTgcRDOContainer_v1;
}  // namespace xAOD

CLASS_DEF(xAOD::sTgcRDOContainer, 1340659463, 1)

#endif
