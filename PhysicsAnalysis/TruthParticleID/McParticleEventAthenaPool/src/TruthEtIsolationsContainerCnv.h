///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// TruthEtIsolationsContainerCnv.h 
// Header file for class TruthEtIsolationsContainerCnv
// Author: S.Binet<binet@cern.ch>
/////////////////////////////////////////////////////////////////// 
#ifndef MCPARTICLEEVENTATHENAPOOL_TRUTHETISOLATIONSCONTAINERCNV_H 
#define MCPARTICLEEVENTATHENAPOOL_TRUTHETISOLATIONSCONTAINERCNV_H 

// STL includes


// AthenaPoolCnvSvc includes
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

// McParticleEvent includes
#include "McParticleEvent/TruthEtIsolationsContainer.h"

// McParticleEventTPCnv includes
#include "McParticleEventTPCnv/TruthEtIsolationsContainer_p1.h"
#include "McParticleEventTPCnv/TruthEtIsolationsContainerCnv_p1.h"

using TruthEtIsolationsContainerCnv =
  T_AthenaPoolTPCnvCnv<TruthEtIsolationsContainer,
                       TruthEtIsolationsContainerCnv_p1>;

#endif //> MCPARTICLEEVENTATHENAPOOL_TRUTHETISOLATIONSCONTAINERCNV_H

