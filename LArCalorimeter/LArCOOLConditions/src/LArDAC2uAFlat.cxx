/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "LArCOOLConditions/LArDAC2uAFlat.h"
#include "LArIdentifier/LArOnlineID_Base.h"

LArDAC2uAFlat::~LArDAC2uAFlat() {}


LArDAC2uAFlat::LArDAC2uAFlat(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId)
  : LArCondFlatBase("LArDAC2uAFlat",onlineId) {
  m_isInitialized=readBlob(attrList,"DAC2uA",msg());

  if (m_pValues.size()!=1) {
    ATH_MSG_ERROR( "Found unexpected number of gains (" << m_pValues.size() <<"). Expected exactly one gain." );
  }

  return;
}


const float& LArDAC2uAFlat::DAC2UA(const HWIdentifier& chid) const {
  return getDataByHash(m_onlineHelper->channel_Hash(chid),0);
}

