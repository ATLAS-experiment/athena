/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//Dear emacs, this is -*-c++-*-

#ifndef LARCOOLCONDITIONS_LARDSPTHRESHOLDSFLAT_H
#define LARCOOLCONDITIONS_LARDSPTHRESHOLDSFLAT_H

#include "LArCOOLConditions/LArCondFlatBase.h"
#include "AthenaKernel/CLASS_DEF.h"
#include "AthenaKernel/CondCont.h"

class IdentifierHash;
class AthenaAttributeList;
class LArOnlineID_Base;
class HWIdentifier;

class LArDSPThresholdsFlat: public LArCondFlatBase {
  
public:
  LArDSPThresholdsFlat() = delete;
  LArDSPThresholdsFlat(const AthenaAttributeList* attrList, const LArOnlineID_Base* onlineId);
  bool good() const { return m_isInitialized && m_onlineHelper && m_nChannels>0; }
  unsigned nChannels() const { return m_nChannels; }

  
  // retrieving DSPThresholds using online ID
  
  float tQThr(const HWIdentifier&  CellID) const;  
  float samplesThr(const HWIdentifier&  CellID) const;
  float trigSumThr(const HWIdentifier&  CellID) const;


  float tQThrByHash(const IdentifierHash& h) const;  
  float samplesThrByHash(const IdentifierHash& h) const;  
  float trigSumThrByHash(const IdentifierHash& h) const;  


private:

  void readBlob(const AthenaAttributeList* attr);

  unsigned m_nChannels{};
  const float* m_ptQThr{};
  const float* m_psamplesThr{};
  const float* m_ptrigSumThr{};

};

CLASS_DEF( LArDSPThresholdsFlat, 194681315 ,1  )

CONDCONT_DEF( LArDSPThresholdsFlat, 148006985 );
#endif 
