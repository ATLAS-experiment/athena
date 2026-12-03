/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

  /**
   * AlgoTool to compute OFC on fly
   *

 - OFC are computed consistently with autocorrelation 
   (by default (NMinBias=-1), these OFC are retrieved)

 - possibility to retrieve OFC for a wanted luminosity (set by NMinBias, 
   the number of minimum bias events per bunch-crossing)
   but they won't be consistent with autocorrelation anymore.
   slower since re-do calculation

 - flag FromDB switches between 
     "take OFC stored in DataBase" 
    and 
     "take OFC stored in datamembers (computed consistently from 
      LArAutoCorrTotal) or recomputed for a wanted luminosity"

   *
   */
#ifndef LAROFCCONDALG_H
#define LAROFCCONDALG_H 

#include "AthenaBaseComps/AthCondAlgorithm.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/WriteCondHandleKey.h"

#include "LArElecCalib/ILArShape.h"
#include "LArElecCalib/ILArOFC.h"
#include "LArElecCalib/ILArNoise.h"
#include "LArElecCalib/ILArPedestal.h"

#include "LArRawConditions/LArAutoCorrTotal.h"
#include "LArRawConditions/LArOFC.h"

#include "LArCabling/LArOnOffIdMapping.h"

class LArOFCCondAlg : public AthCondAlgorithm {
public:
  using AthCondAlgorithm::AthCondAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

private:
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_LArOnOffIdMappingObjKey{this, "LArOnOffIdMappingObjKey", "LArOnOffIdMap", "Key to read LArOnOffIdMapping object"};
  SG::ReadCondHandleKey<ILArShape> m_LArShapeObjKey{this, "LArShapeObjKey", "LArShapeSym", "Key to read LArShape object"};
  SG::ReadCondHandleKey<ILArNoise> m_LArNoiseObjKey{this, "LArNoiseObjKey", "LArNoiseSym", "Key to read LArNoise object"};
  SG::ReadCondHandleKey<ILArPedestal> m_LArPedestalObjKey{this, "LArPedestalObjKey", "LArPedestal", "Key to read LArPedestal object"};
  SG::ReadCondHandleKey<LArAutoCorrTotal> m_LArAutoCorrTotalObjKey{this, "LArAutoCorrTotalObjKey", "LArAutoCorrTotal", "Key to read LArAutoCorrTotal object"};

  SG::WriteCondHandleKey<LArOFC> m_LArOFCObjKey{this, "LArOFCObjKey", "LArOFC", "Key to write LArOFC object"};

  FloatProperty m_Nminbias{this, "Nminbias", 0};
  BooleanProperty m_isMC{this, "isMC", true};
  BooleanProperty m_isSuperCell{this, "isSuperCell", false};
  UnsignedIntegerProperty m_firstSample{this, "firstSample", 0, "First sample to use for in-time event on the full pulse shape"};
  BooleanProperty m_useHighestGainAutoCorr{this, "useHighestGainAutoCorr", false};

  unsigned int findTheNSamples(ILArShape::ShapeRef_t Shape,
                           unsigned int nsamples_AC_OFC,
                                           unsigned int nsamples_shape) const;

  BooleanProperty m_Dump{this, "DumpOFCCondAlg", false};

  Gaudi::Property<size_t> m_nGains{this, "NGains", 3UL};
};

#endif
