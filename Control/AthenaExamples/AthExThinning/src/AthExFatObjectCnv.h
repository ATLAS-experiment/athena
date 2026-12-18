///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// AthExFatObjectCnv.h 
// Header file for class AthExFatObjectCnv
// Author: S.Binet<binet@cern.ch>
/////////////////////////////////////////////////////////////////// 
#ifndef ATHEXTHINNING_AthExFATOBJECTCNV_H 
#define ATHEXTHINNING_AthExFATOBJECTCNV_H 

// STL includes


// AthenaPoolCnvSvc includes
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

// AthExThinning includes
#include "AthExThinning/AthExFatObject.h"
#include "AthExThinning/AthExFatObject_p1.h"
#include "AthExFatObjectCnv_p1.h"

using AthExFatObjectCnv =
  T_AthenaPoolTPCnvCnv<AthExFatObject,
                       AthExFatObjectCnv_p1>;

#endif //> ATHEXTHINNING_ATHEXFATOBJECTCNV_H

