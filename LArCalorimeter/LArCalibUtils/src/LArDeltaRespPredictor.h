//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef LARDELTARESPPREDICTOR_H
#define LARDELTARESPPREDICTOR_H

#include "AthenaBaseComps/AthAlgorithm.h"

#include "LArRawConditions/LArWFParams.h"
#include "LArRawConditions/LArCaliWave.h"

#include "LArWFParamTool.h"
#include "LArDeltaRespTool.h" 
#include "LArCabling/LArOnOffIdMapping.h"
#include "StoreGate/ReadCondHandleKey.h"

#include <vector>
#include <string>

class LArDeltaRespPredictor : public AthAlgorithm
{
 public:
 
  using AthAlgorithm::AthAlgorithm;

  ~LArDeltaRespPredictor();

  //standard algorithm methods
  StatusCode initialize() ; 
  StatusCode execute(const EventContext&) {return StatusCode::SUCCESS;} //empty method
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}
 
 private:

  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this, "OnOffMap", "LArOnOffIdMap", "SG key for mapping object"};

  StringArrayProperty m_keylist{this, "KeyList", {"HIGH", "MEDIUM", "LOW"}};

};

#endif
