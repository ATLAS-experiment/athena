/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "LArCOOLConditions/LArMphysOverMcalFlat.h"
#include "LArIdentifier/LArOnlineID_Base.h"


LArMphysOverMcalFlat::~LArMphysOverMcalFlat() {}


LArMphysOverMcalFlat::LArMphysOverMcalFlat(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId)
  : LArCondFlatBase("LArMphysOverMcalFlat",onlineId)
{
  m_isInitialized=readBlob(attrList,"MphysOverMcal",msg());

  return;
}

const float& LArMphysOverMcalFlat::MphysOverMcal(const HWIdentifier& chid, int gain) const {
  return getDataByHash(m_onlineHelper->channel_Hash(chid),gain);
}

