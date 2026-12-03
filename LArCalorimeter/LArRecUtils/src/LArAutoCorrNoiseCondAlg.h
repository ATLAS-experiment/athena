/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARAUTOCORRNOISECONDALG_H
#define LARAUTOCORRNOISECONDALG_H

#include "AthenaBaseComps/AthCondAlgorithm.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/WriteCondHandleKey.h"

#include "LArCabling/LArOnOffIdMapping.h"
#include "LArRawConditions/LArMCSym.h"

#include "LArElecCalib/ILArAutoCorr.h"

#include "LArRawConditions/LArAutoCorrNoise.h"

class LArAutoCorrNoise;

class LArAutoCorrNoiseCondAlg : public AthCondAlgorithm
{
public:
  using AthCondAlgorithm::AthCondAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

private:
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_LArOnOffIdMappingObjKey{this, "LArOnOffIdMappingObjKey", "LArOnOffIdMap", "Key to read LArOnOffIdMapping object"};
  SG::ReadCondHandleKey<LArMCSym>          m_LArMCSymObjKey{this, "LArMCSymObjKey", "LArMCSym", "Key to read LArMCSym object"};

  SG::ReadCondHandleKey<ILArAutoCorr> m_LArAutoCorrObjKey{this, "LArAutoCorrObjKey", "LArAutoCorrSym", "Key to read LArAutoCorr object"};

  SG::WriteCondHandleKey<LArAutoCorrNoise> m_LArAutoCorrNoiseObjKey{this, "LArAutoCorrNoiseObjKey", "LArAutoCorrNoise", "Key to write LArAutoCorrNoise object"};

  BooleanProperty m_isSuperCell{this, "isSuperCell", false};
  BooleanProperty m_MCsym{this, "MCsym", true};

  unsigned int m_nGains = 0U;
  IntegerProperty m_nSampl{this, "nSampl", 4};
};

#endif
