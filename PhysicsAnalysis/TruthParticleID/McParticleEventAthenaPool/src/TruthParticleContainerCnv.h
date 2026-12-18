///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// TruthParticleContainerCnv.h 
// Header file for class TruthParticleContainerCnv
// Author: S.Binet<binet@cern.ch>
/////////////////////////////////////////////////////////////////// 
#ifndef MCPARTICLEEVENTATHENAPOOL_TRUTHPARTICLECONTAINERCNV_H 
#define MCPARTICLEEVENTATHENAPOOL_TRUTHPARTICLECONTAINERCNV_H 

// STL includes


// AthenaPoolCnvSvc includes
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

// McParticleEvent includes
#include "McParticleEvent/TruthParticleContainer.h"
#include "McParticleKernel/ITruthParticleCnvTool.h"

// McParticleEventTPCnv includes
#include "McParticleEventTPCnv/TruthParticleContainer_p6.h"
#include "McParticleEventTPCnv/TruthParticleContainerCnv_p5.h"
#include "McParticleEventTPCnv/TruthParticleContainerCnv_p6.h"

using TruthParticleContainerCnv =
  T_AthenaPoolTPCnvCnv<TruthParticleContainer,
                       TruthParticleContainerCnv_p6,
                       TruthParticleContainerCnv_p5>;

#endif //> MCPARTICLEEVENTATHENAPOOL_TRUTHPARTICLECONTAINERCNV_H
