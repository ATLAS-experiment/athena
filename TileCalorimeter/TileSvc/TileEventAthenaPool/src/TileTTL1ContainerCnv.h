///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// TileTTL1ContainerCnv.h 
// Header file for class TileTTL1ContainerCnv
// Author: Alexander Solodkov <Sanya.Solodkov@cern.ch>
// Date:   June 2009
/////////////////////////////////////////////////////////////////// 
#ifndef TILEEVENTATHENAPOOL_TILETTL1CONTAINERCNV_H 
#define TILEEVENTATHENAPOOL_TILETTL1CONTAINERCNV_H 

// AthenaPoolCnvSvc includes
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

// TileTPCnv includes
#include "TileTPCnv/TileTTL1Container_p1.h"
#include "TileTPCnv/TileTTL1ContainerCnv_p1.h"

// TileEvent includes
#include "TileEvent/TileTTL1Container.h"

using TileTTL1ContainerCnv =
  T_AthenaPoolTPCnvCnv<TileTTL1Container,
                       TileTTL1ContainerCnv_p1,
                       T_TPCnvNull<TileTTL1Container> >;

#endif //> TILEEVENTATHENAPOOL_TILETTL1CONTAINERCNV_H
