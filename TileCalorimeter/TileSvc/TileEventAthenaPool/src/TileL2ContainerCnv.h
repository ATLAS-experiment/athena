///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// TileL2ContainerCnv.h 
// Header file for class TileL2ContainerCnv
// Author: Aranzazu Ruiz <aranzazu.ruiz.martinez@cern.ch>
// Date:   July 2008
/////////////////////////////////////////////////////////////////// 
#ifndef TILEEVENTATHENAPOOL_TILEL2CONTAINERCNV_H 
#define TILEEVENTATHENAPOOL_TILEL2CONTAINERCNV_H 

// AthenaPoolCnvSvc includes
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

// TileTPCnv includes
#include "TileTPCnv/TileL2Container_p1.h"
#include "TileTPCnv/TileL2Container_p2.h"
#include "TileTPCnv/TileL2ContainerCnv_p1.h"
#include "TileTPCnv/TileL2ContainerCnv_p2.h"

// TileEvent includes
#include "TileEvent/TileL2Container.h"

using TileL2ContainerCnv =
  T_AthenaPoolTPCnvCnv<TileL2Container,
                       TileL2ContainerCnv_p2,
                       TileL2ContainerCnv_p1,
                       T_TPCnvNull<TileL2Container> >;

#endif //> TILEEVENTATHENAPOOL_TILEL2CONTAINERCNV_H
