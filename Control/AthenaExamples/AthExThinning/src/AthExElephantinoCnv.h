///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// AthExElephantinoCnv.h 
// Header file for class AthExElephantinoCnv
// Author: S.Binet<binet@cern.ch>
/////////////////////////////////////////////////////////////////// 
#ifndef ATHEXTHINNING_AthExELEPHANTINOCNV_H 
#define ATHEXTHINNING_AthExELEPHANTINOCNV_H 

// STL includes


// AthenaPoolCnvSvc includes
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

// AthExThinning includes
#include "AthExThinning/AthExElephantino.h"
#include "AthExThinning/AthExElephantino_p1.h"
#include "AthExElephantinoCnv_p1.h"

using AthExElephantinoCnv =
  T_AthenaPoolTPCnvCnv<AthExElephantino,
                       AthExElephantinoCnv_p1>;

#endif //> ATHEXTHINNING_AthExELEPHANTINOCNV_H

