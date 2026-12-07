/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_DICT_H
#define XAODMUONRAWDATA_DICT_H

#include "xAODCore/tools/DictHelpers.h"

#include "xAODMuonRawData/MuonRDO.h"
#include "xAODMuonRawData/MuonRDOContainer.h"

#include "xAODMuonRawData/MmRDO.h"
#include "xAODMuonRawData/MmRDOAuxContainer.h"
#include "xAODMuonRawData/MmRDOContainer.h"

#include "xAODMuonRawData/sTgcRDO.h"
#include "xAODMuonRawData/sTgcRDOAuxContainer.h"
#include "xAODMuonRawData/sTgcRDOContainer.h"

#include "xAODMuonRawData/MuonRobHeader.h"
#include "xAODMuonRawData/MuonRobHeaderAuxContainer.h"
#include "xAODMuonRawData/MuonRobHeaderContainer.h"

// Instantiate all necessary types for the dictionary.
namespace {
  struct GCCXML_DUMMY_INSTANTIATION_XAODMUONRAWDATA {
    XAOD_INSTANTIATE_NS_CONTAINER_TYPES(xAOD, MuonRDOContainer_v1);
    XAOD_INSTANTIATE_NS_CONTAINER_TYPES(xAOD, MmRDOContainer_v1);
    XAOD_INSTANTIATE_NS_CONTAINER_TYPES(xAOD, sTgcRDOContainer_v1);
    XAOD_INSTANTIATE_NS_CONTAINER_TYPES(xAOD, MuonRobHeaderContainer_v1);
  };
}  // namespace

#endif  // XAODMUONRAWDATA_DICT_H
