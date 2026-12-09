/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Dear emacs, this is -*-c++-*-
#ifndef LARCOOLCONDITIONS_LARHVSCALECORRFLAT_H
#define LARCOOLCONDITIONS_LARHVSCALECORRFLAT_H

#include "LArElecCalib/ILArHVScaleCorr.h" 
#include "LArCOOLConditions/LArSingleFloatBlob.h"
#include "LArCOOLConditions/LArCondFlatBase.h"

class CondAttrListCollection;
class LArOnlineID_Base;

class LArHVScaleCorrFlat: public ILArHVScaleCorr,
			  public LArCondFlatBase,
			  public LArSingleFloatBlob {
public:
  LArHVScaleCorrFlat() = delete;
  LArHVScaleCorrFlat(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId);
  virtual ~LArHVScaleCorrFlat();
  
  bool good() const { return m_isInitialized && m_onlineHelper && m_nChannels>0; }

  // retrieving HVScaleCorr using online ID  
  virtual const float& HVScaleCorr(const HWIdentifier& chid) const;

};

#include "AthenaKernel/CondCont.h"
CLASS_DEF( LArHVScaleCorrFlat , 245481026 , 1 )
CONDCONT_MIXED_DEF( LArHVScaleCorrFlat, 11793039, ILArHVScaleCorr );
#endif 
