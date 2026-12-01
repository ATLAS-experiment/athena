/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARNOISE2NTUPLE_H
#define LARNOISE2NTUPLE_H

#include "LArCond2NtupleBase.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "LArElecCalib/ILArNoise.h"


class ATLAS_NOT_THREAD_SAFE LArNoise2Ntuple : public LArCond2NtupleBase
{
 public:
  using LArCond2NtupleBase::LArCond2NtupleBase;
  ~LArNoise2Ntuple();

  //standard algorithm methods
  virtual StatusCode initialize() override;
  virtual StatusCode stop() override;

 private:

  // Property: OFC coefficients (conditions input).
  SG::ReadCondHandleKey<ILArNoise> m_contKey
    {this, "ContainerKey", "LArNoise", "SG Key of noise conditions object" };
  StringProperty m_ntName {this, "NtupleName", "NOISE", "Ntuple name" };
};

#endif
