/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

///////////////////////////////////////////////////////////////////
//  Header file for ProcessedIOVCollCnv
//  author Marjorie Shapiro <mdshapiro@lbl.gov>
//  This class uses TP separation
///////////////////////////////////////////////////////////////////

#ifndef LUMIBLOCKCOLLECTIONCNV__H
#define LUMIBLOCKCOLLECTIONCNV__H

#include "LumiBlockData/LumiBlockCollection.h"
#include "LumiBlockTPCnv/LumiBlockCollectionCnv_p1.h"
#include "LumiBlockTPCnv/LumiBlockCollectionCnv_p2.h"
#include "AthenaPoolCnvSvc/T_AthenaPoolTPCnvCnv.h"

using LumiBlockCollectionCnv =
  T_AthenaPoolTPCnvCnv<LumiBlockCollection,
                       LumiBlockCollectionCnv_p2,
                       LumiBlockCollectionCnv_p1>;

#endif  // LUMIBLOCKCOLLECTIONCNV__H

