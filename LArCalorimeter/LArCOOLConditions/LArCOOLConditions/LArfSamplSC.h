/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Dear emacs, this is -*-c++-*-
#ifndef LARCOOLCONDITIONS_FSAMPLSC_H
#define LARCOOLCONDITIONS_FSAMPLSC_H

#include "LArElecCalib/ILArfSampl.h" 
#include "LArCOOLConditions/LArSingleFloatBlob.h"
#include "LArCOOLConditions/LArCondFlatBase.h"


class CondAttrListCollection;
class LArOnlineID_Base;

class LArfSamplSC: public ILArfSampl,
		   public LArCondFlatBase,
		   public LArSingleFloatBlob {

public:
  LArfSamplSC()=delete; 
  LArfSamplSC(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineID);

  virtual ~LArfSamplSC()=default;

  bool good() const { return m_isInitialized && m_onlineHelper && m_nChannels>0; }
  
  // retrieving LArfSampl using online ID  
  virtual const float& FSAMPL(const HWIdentifier& chid) const;

  // retrieving LArfSampl using offline ID  
  virtual const float& FSAMPL(const Identifier& id) const; 
  
private:
  //static const float errorcode;
  const float m_null=0;

};

#include "AthenaKernel/CondCont.h"
CLASS_DEF( LArfSamplSC , 174984919, 1 )
CONDCONT_DEF( LArfSamplSC, 188510651, ILArfSampl );

#endif 
