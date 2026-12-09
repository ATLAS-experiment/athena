/*
  Copyright (C) 2002-2019 CERN for the benefit of the ATLAS collaboration
*/

//Dear emacs, this is -*-c++-*-

#ifndef LARCOOLCONDITIONS_LARAUTOCORRSUPERCELL_H
#define LARCOOLCONDITIONS_LARAUTOCORRSUPERCELL_H

#include "LArElecCalib/ILArAutoCorr.h" 
#include "LArCOOLConditions/LArCondFlatBase.h"
#include "LArCOOLConditions/LArAutoCorrBlob.h"

class CondAttrListCollection;
class LArOnlineID_Base;

class LArAutoCorrSC: 
  public ILArAutoCorr, public LArCondFlatBase, public LArAutoCorrBlob
{  
public:
  LArAutoCorrSC()=delete;

  LArAutoCorrSC(const CondAttrListCollection* attrList, const LArOnlineID_Base* onlineId);
  virtual ~LArAutoCorrSC()=default;

  bool good() const { return m_isInitialized && m_onlineHelper && m_nChannels>0; }

  virtual  AutoCorrRef_t autoCorr(const HWIdentifier&  CellID, int gain) const ;  
  
};
#include "AthenaKernel/CondCont.h"
CLASS_DEF( LArAutoCorrSC , 219258685, 1 )
CONDCONT_DEF( LArAutoCorrSC, 169266589, ILArAutoCorr );


#endif 
