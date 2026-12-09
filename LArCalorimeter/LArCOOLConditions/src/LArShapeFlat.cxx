/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "LArCOOLConditions/LArShapeFlat.h"
#include "LArIdentifier/LArOnlineID_Base.h"
#include "AthenaPoolUtilities/CondAttrListCollection.h"
#include "CoralBase/Blob.h"

LArShapeFlat::~LArShapeFlat() {}


LArShapeFlat::LArShapeFlat(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId)
  : LArCondFlatBase("LArShapeFlat",onlineId)
{
  m_isInitialized=readBlob(attrList,msg());
}


LArShapeFlat::ShapeRef_t LArShapeFlat::Shape(const HWIdentifier&  onId, int gain, int tbin, int/* mode*/) const {
  if (tbin!=0) return ShapeRef_t(nullptr,nullptr);
  return this->ShapeByHash(m_onlineHelper->channel_Hash(onId),gain);  
}

LArShapeFlat::ShapeRef_t LArShapeFlat::ShapeDer(const HWIdentifier&  onId, int gain, int tbin, int /*mode*/) const {
  if (tbin!=0) return ShapeRef_t(nullptr,nullptr);
  return this->ShapeDerByHash(m_onlineHelper->channel_Hash(onId),gain);  
}

float LArShapeFlat::timeOffset(const HWIdentifier&  CellID, int gain) const {
  const IdentifierHash hs=m_onlineHelper->channel_Hash(CellID);
  return m_pTimeOffset[gain][hs];
}



unsigned LArShapeFlat::nTimeBins(const HWIdentifier&, int) const {
  return 1;
}


float LArShapeFlat::timeBinWidth(const HWIdentifier&, int ) const {
  return (25./24.);
}

