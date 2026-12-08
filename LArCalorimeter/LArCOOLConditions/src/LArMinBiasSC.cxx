/*
  Copyright (C) 2002-2022 CERN for the benefit of the ATLAS collaboration
*/

#include "LArCOOLConditions/LArMinBiasSC.h"
#include "LArIdentifier/LArOnlineID_Base.h"

LArMinBiasSC::LArMinBiasSC(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId)
  : LArCondFlatBase ("LArMinBiasSC",onlineId)
{
  if (initializeBase().isFailure()) return;
 
  readBlob(attrList,"MinBias",msg());

  if (m_pValues.size()!=1) {
    ATH_MSG_ERROR( "Found unexpected number of gains (" << m_pValues.size() <<"). Expected exactly one gain." );
  }

  return;
}

LArMinBiasSC::~LArMinBiasSC() {}


const float& LArMinBiasSC::minBiasRMS(const HWIdentifier& hwid) const {
  const IdentifierHash hash=m_onlineHelper->channel_Hash(hwid);
  return this->getDataByHash(hash, 0);
}

