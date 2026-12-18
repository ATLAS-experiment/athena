///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// TileCosmicMuonContainerCnv.h 
// Header file for class TileCosmicMuonContainerCnv
// Author: Aranzazu Ruiz <aranzazu.ruiz.martinez@cern.ch>
// Date:   July 2008
// Revised:   July 2009 maneira@lip.pt
/////////////////////////////////////////////////////////////////// 
#ifndef TILEEVENTATHENAPOOL_TILECOSMICMUONCONTAINERCNV_H 
#define TILEEVENTATHENAPOOL_TILECOSMICMUONCONTAINERCNV_H 

// AthenaPoolCnvSvc includes
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

// TileTPCnv includes
#include "TileTPCnv/TileCosmicMuonContainer_p1.h"
#include "TileTPCnv/TileCosmicMuonContainer_p2.h"
#include "TileTPCnv/TileCosmicMuonContainerCnv_p1.h"
#include "TileTPCnv/TileCosmicMuonContainerCnv_p2.h"

// TileEvent includes
#include "TileEvent/TileCosmicMuonContainer.h"

using TileCosmicMuonContainerCnv =
  T_AthenaPoolTPCnvCnv<TileCosmicMuonContainer,
                       TileCosmicMuonContainerCnv_p2,
                       TileCosmicMuonContainerCnv_p1,
                       T_TPCnvNull<TileCosmicMuonContainer> >;

#endif //> TILEEVENTATHENAPOOL_TILECOSMICMUONCONTAINERCNV_H
