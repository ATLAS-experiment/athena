/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/**
 * @class LArShapeCompleteMaker
 * @author Nicolas.Berger@cern.ch
 *   */

#ifndef LArShapeCompleteMaker_H
#define LArShapeCompleteMaker_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "LArCafJobs/ILArShapeDumperTool.h"
#include "StoreGate/ReadCondHandleKey.h"
#include <string>

class MsgStream;
class StoreGateSvc;
class ILArShape;
class HWIdentifier;
class Identifier;
class LArOnlineID;
namespace LArSamples{
  class DataStore;
}

class ATLAS_NOT_THREAD_SAFE LArShapeCompleteMaker : public AthAlgorithm
{
 public:
  using AthAlgorithm::AthAlgorithm;

  //standart algorithm methods
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) override;
  virtual StatusCode finalize() override;
  
 private:
   
  const LArOnlineID* m_onlineHelper = nullptr;  

  LArSamples::DataStore* m_template{};

  ToolHandle<ILArShapeDumperTool> m_dumperTool{"LArShapeDumperTool"};
  
  UnsignedIntegerProperty m_nSamples{this, "NSamples", 5};
  UnsignedIntegerProperty m_nPhases{this, "NPhases", 17};
  UnsignedIntegerProperty m_iPhase{this, "IPhase", 8};
  IntegerProperty m_minNPulses{this, "MinNPulses", 0};
  StringProperty m_shapeErrorFileName{this, "ShapeErrorFileName", ""};
  StringProperty m_outputFileName{this, "OutputFileName", ""};
  StringProperty m_outputTemplateFileName{this, "OutputTemplateFileName", ""};
  StringProperty m_sgKey{this, "StoreGateKey", "LArResiduals"};
  StringProperty m_groupingType{this, "GroupingType", "ExtendedSubDetector"};

  SG::ReadCondHandleKey<LArOnOffIdMapping> m_onOffMapKey
    { this, "LArOnOffIdMappingKey", "LArOnOffIdMapping", "LArOnOffIdMapping key" };
};

#endif
