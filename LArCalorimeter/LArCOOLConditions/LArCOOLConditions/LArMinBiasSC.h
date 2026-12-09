/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Dear emacs, this is -*-c++-*-
#ifndef LARCOOLCONDITIONS_LARMINBIASSC_H
#define LARCOOLCONDITIONS_LARMINBIASSC_H

#include "LArElecCalib/ILArMinBias.h" 
#include "LArCOOLConditions/LArSingleFloatBlob.h"
#include "LArCOOLConditions/LArCondFlatBase.h"


class CondAttrListCollection;
class LArOnlineID_Base;

class LArMinBiasSC: public ILArMinBias,
                          public LArCondFlatBase,
		          public LArSingleFloatBlob {

public:
  LArMinBiasSC() = delete; 
  LArMinBiasSC(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId);

  virtual ~LArMinBiasSC();

  bool good() const { return m_isInitialized && m_onlineHelper && m_nChannels>0; }
  
  // retrieving LArMinBias using online ID  
  virtual const float& minBiasRMS(const HWIdentifier& chid) const;

private:
  //static const float errorcode;

};
#include "AthenaKernel/CondCont.h"
CLASS_DEF( LArMinBiasSC ,156198230 , 1 )
CONDCONT_DEF( LArMinBiasSC, 98956242, ILArMinBias );

#endif 
