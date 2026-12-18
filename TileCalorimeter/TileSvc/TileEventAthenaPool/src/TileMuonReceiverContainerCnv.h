///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// TileMuonReceiverContainerCnv.h 
// Header file for class TileMuonReceiverContainerCnv
// Author: Joao Gentil Saraiva <joao.gentil.saraiva@cern.ch>
// Date:   March 2014
/////////////////////////////////////////////////////////////////// 
#ifndef TILEEVENTATHENAPOOL_TILEMUONRECEIVERCONTAINERCNV_H 
#define TILEEVENTATHENAPOOL_TILEMUONRECEIVERCONTAINERCNV_H 

// AthenaPoolCnvSvc includes
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

// TileTPCnv includes
#include "TileTPCnv/TileMuonReceiverContainer_p1.h"
#include "TileTPCnv/TileMuonReceiverContainerCnv_p1.h"

// TileEvent includes
#include "TileEvent/TileMuonReceiverContainer.h"

using TileMuonReceiverContainerCnv =
  T_AthenaPoolTPCnvCnv<TileMuonReceiverContainer,
                       TileMuonReceiverContainerCnv_p1,
                       T_TPCnvNull<TileMuonReceiverContainer> >;

#endif
