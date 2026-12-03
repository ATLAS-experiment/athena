/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARMINBIAS2NTUPLE_H
#define LARMINBIAS2NTUPLE_H

#include "LArCond2NtupleBase.h"
#include "LArElecCalib/ILArMinBiasAverage.h"
#include "LArElecCalib/ILArMinBias.h"


class LArMinBias2Ntuple : public LArCond2NtupleBase
{
 public:
  using LArCond2NtupleBase::LArCond2NtupleBase;
  ~LArMinBias2Ntuple();

  //standard algorithm methods
  virtual StatusCode initialize();
  virtual StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}
 private:

  SG::ReadCondHandleKey<ILArMinBias> m_contKey{this,"ContainerKey","LArMinBias"};
  SG::ReadCondHandleKey<ILArMinBiasAverage> m_contKeyAv{this,"ContainerKeyAv","LArPileupAverage"};
  bool m_isPileup{false};
  StringProperty m_ntTitleProp{this, "NtupleTitle", "MinBias"};
  StringProperty m_ntpathProp{this, "NtupleName", "/NTUPLES/FILE1/MINBIAS"};
};

#endif
