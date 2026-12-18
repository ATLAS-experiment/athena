/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TRKEVENTATHENAPOOL_CLUSTERSPLITPROBABILITYCONTAINERCNV_H
#define TRKEVENTATHENAPOOL_CLUSTERSPLITPROBABILITYCONTAINERCNV_H

#include "TrkEventUtils/ClusterSplitProbabilityContainer.h"

#include "TrkEventTPCnv/TrkClusterSplitProbabilityContainer/ClusterSplitProbabilityContainer_p1.h"
#include "TrkEventTPCnv/TrkClusterSplitProbabilityContainer/ClusterSplitProbabilityContainerCnv_p1.h"
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"


using ClusterSplitProbabilityContainerCnv =
  T_AthenaPoolTPCnvCnv<Trk::ClusterSplitProbabilityContainer,
                       Trk::ClusterSplitProbabilityContainerCnv_p1>;

#endif // TRKEVENTATHENAPOOL_CLUSTERSPLITPROBABILITYCONTAINERCNV_H
