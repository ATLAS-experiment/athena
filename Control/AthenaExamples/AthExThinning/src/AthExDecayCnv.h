///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// AthExDecayCnv.h 
// Header file for class AthExDecayCnv
// Author: S.Binet<binet@cern.ch>
/////////////////////////////////////////////////////////////////// 
#ifndef ATHEXTHINNING_AthExDECAYCNV_H 
#define ATHEXTHINNING_AthExDECAYCNV_H 

// STL includes


// AthenaPoolCnvSvc includes
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

// AthExThinning includes
#include "AthExThinning/AthExDecay.h"
#include "AthExThinning/AthExDecay_p1.h"
#include "AthExDecayCnv_p1.h"

using AthExDecayCnv =
  T_AthenaPoolTPCnvCnv<AthExDecay,
                       AthExDecayCnv_p1>;

#endif //> ATHEXTHINNING_AthExDECAYCNV_H
