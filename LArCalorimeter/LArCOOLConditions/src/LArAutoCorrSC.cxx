/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "LArCOOLConditions/LArAutoCorrSC.h" 
#include "AthenaPoolUtilities/CondAttrListCollection.h"
#include "LArIdentifier/LArOnlineID_Base.h"


LArAutoCorrSC::LArAutoCorrSC(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId)
  : LArCondFlatBase ("LArAutoCorrSC",onlineId)
{
  if (initializeBase().isFailure()) return;
 
  if (!attrList) return;

  readBlob(attrList,msg());

}

ILArAutoCorr::AutoCorrRef_t LArAutoCorrSC::autoCorr(const HWIdentifier& hwid, int /*gain*/) const { 
  const IdentifierHash hash=m_onlineHelper->channel_Hash(hwid);
  return this->autocorrByHash(hash,0);
}

