/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "LArCOOLConditions/LArHVScaleCorrFlat.h"
#include "LArIdentifier/LArOnlineID_Base.h"



LArHVScaleCorrFlat::~LArHVScaleCorrFlat() 
{}


LArHVScaleCorrFlat::LArHVScaleCorrFlat(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId)
  : LArCondFlatBase("LArHVScaleCorrFlat",onlineId)
{
  m_isInitialized=readBlob(attrList,"HVScaleCorr",msg());

  if (m_pValues.size()!=1) {
    ATH_MSG_ERROR( "Found unexpected number of gains (" << m_pValues.size() <<"). Expected exactly one gain." );
 }

  return;
}


const float& LArHVScaleCorrFlat::HVScaleCorr(const HWIdentifier& chid) const {
  return getDataByHash(m_onlineHelper->channel_Hash(chid),0);

}

