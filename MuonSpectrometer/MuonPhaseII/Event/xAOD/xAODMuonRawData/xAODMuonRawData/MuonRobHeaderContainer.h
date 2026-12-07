/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_MUONROBHEADERCONTAINER_H
#define XAODMUONRAWDATA_MUONROBHEADERCONTAINER_H

#include "xAODMuonRawData/MuonRobHeader.h"

namespace xAOD {
  /// @brief The ROB headers of one technology (one container per RDO container, e.g. MmRobHeaders)
  using MuonRobHeaderContainer_v1 = DataVector<MuonRobHeader_v1>;
  using MuonRobHeaderContainer = MuonRobHeaderContainer_v1;
}  // namespace xAOD

CLASS_DEF(xAOD::MuonRobHeaderContainer, 1305215086, 1)

#endif
