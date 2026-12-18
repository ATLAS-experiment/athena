///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// TileMuContainerCnv.h 
// Header file for class TileMuContainerCnv
// Author: Aranzazu Ruiz <aranzazu.ruiz.martinez@cern.ch>
// Date:   July 2008
/////////////////////////////////////////////////////////////////// 
#ifndef TILEEVENTATHENAPOOL_TILEMUCONTAINERCNV_H 
#define TILEEVENTATHENAPOOL_TILEMUCONTAINERCNV_H 

// AthenaPoolCnvSvc includes
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

// TileTPCnv includes
#include "TileTPCnv/TileMuContainer_p1.h"
#include "TileTPCnv/TileMuContainerCnv_p1.h"

// TileEvent includes
#include "TileEvent/TileMuContainer.h"

using TileMuContainerCnv =
  T_AthenaPoolTPCnvCnv<TileMuContainer,
                       TileMuContainerCnv_p1,
                       T_TPCnvNull<TileMuContainer> >;

#endif //> TILEEVENTATHENAPOOL_TILEMUCONTAINERCNV_H
