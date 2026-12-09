/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "EvgenProdTools/CopyEventWeight.h"
#include "../CountHepMC.h"
#include "EvgenProdTools/FillFilterValues.h" 
#include "../FixHepMC.h"
#include "EvgenProdTools/GenWeightDeclaration.h"
#include "../TestHepMC.h"
#include "../EvgenOTFTopUpSvc.h"
#include "EvgenProdTools/SimTimeEstimate.h"

DECLARE_COMPONENT( CopyEventWeight )
DECLARE_COMPONENT( CountHepMC )
DECLARE_COMPONENT( FillFilterValues )
DECLARE_COMPONENT( FixHepMC )
DECLARE_COMPONENT( GenWeightDeclaration )
DECLARE_COMPONENT( TestHepMC )
DECLARE_COMPONENT( EvgenOTFTopUpSvc )
DECLARE_COMPONENT( SimTimeEstimate )

