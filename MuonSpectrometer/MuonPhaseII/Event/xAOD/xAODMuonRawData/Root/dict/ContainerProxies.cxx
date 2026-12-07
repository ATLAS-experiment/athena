/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// EDM include(s):
#include "xAODCore/AddDVProxy.h"

// Local include(s):
#include "xAODMuonRawData/MmRDOContainer.h"
#include "xAODMuonRawData/MuonRobHeaderContainer.h"
#include "xAODMuonRawData/sTgcRDOContainer.h"

// Set up the collection proxies. Not for MuonRDOContainer_v1: MuonRDO_v1 is abstract (the proxy needs
// a default constructible element) and the base container is only used as a view, never written.
ADD_NS_DV_PROXY(xAOD, MmRDOContainer_v1);
ADD_NS_DV_PROXY(xAOD, sTgcRDOContainer_v1);
ADD_NS_DV_PROXY(xAOD, MuonRobHeaderContainer_v1);
