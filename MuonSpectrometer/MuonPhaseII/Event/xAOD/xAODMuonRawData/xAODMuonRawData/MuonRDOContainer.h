/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_MUONRDOCONTAINER_H
#define XAODMUONRAWDATA_MUONRDOCONTAINER_H

#include "xAODMuonRawData/MuonRDO.h"

namespace xAOD {
  /// @brief Container of RDOs of any technology. Not meant to own the RDOs (no aux container):
  /// view container (SG::VIEW_ELEMENTS) over the technology containers, e.g. for common monitoring.
  using MuonRDOContainer_v1 = DataVector<MuonRDO_v1>;
  using MuonRDOContainer = MuonRDOContainer_v1;
}  // namespace xAOD

CLASS_DEF(xAOD::MuonRDOContainer, 1222981817, 1)

#endif
