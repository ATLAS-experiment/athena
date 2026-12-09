/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Dear emacs, this is -*-c++-*-
#ifndef LARCOOLCONDITIONS_LARMPHYSOVERMCALFLAT_H
#define LARCOOLCONDITIONS_LARMPHYSOVERMCALFLAT_H

#include "LArElecCalib/ILArMphysOverMcal.h" 
#include "LArCOOLConditions/LArSingleFloatBlob.h"
#include "LArCOOLConditions/LArCondFlatBase.h"

class CondAttrListCollection;
class LArOnlineID_Base;

class LArMphysOverMcalFlat: public ILArMphysOverMcal,
			    public LArCondFlatBase,
			    public LArSingleFloatBlob {
			    
public:
  LArMphysOverMcalFlat() = delete;
  LArMphysOverMcalFlat(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId);
  virtual ~LArMphysOverMcalFlat();
  
  bool good() const { return m_isInitialized && m_onlineHelper && m_nChannels>0; }

  // retrieving MphysOverMcal using online ID  
  virtual const float& MphysOverMcal(const HWIdentifier& chid, int gain) const;

};

#include "AthenaKernel/CondCont.h"
CLASS_DEF( LArMphysOverMcalFlat , 219931062 , 1 )
CONDCONT_DEF( LArMphysOverMcalFlat, 261355674, ILArMphysOverMcal );
#endif 
