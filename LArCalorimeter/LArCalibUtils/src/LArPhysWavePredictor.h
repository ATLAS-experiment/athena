//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef LARPHYSWAVEPREDICTOR_H
#define LARPHYSWAVEPREDICTOR_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "Identifier/HWIdentifier.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "LArRecConditions/LArBadChannelCont.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "LArRecConditions/LArBadChannelMask.h"

#include <vector>
#include <string>

#include "CxxUtils/checker_macros.h"


class LArOnlineID_Base;

class ATLAS_NOT_THREAD_SAFE LArPhysWavePredictor : public AthAlgorithm
{
 public:
  using AthAlgorithm::AthAlgorithm;

  ~LArPhysWavePredictor();

  StatusCode initialize() ; 
  StatusCode execute(const EventContext&) {return StatusCode::SUCCESS;}
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}

 private:
  
  SG::ReadCondHandleKey<LArBadChannelCont> m_BCKey {this, "BadChanKey", "LArBadChannel", "SG key for LArBadChan object"};
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this,"CablingKey","LArOnOffIdMap","SG Key of LArOnOffIdMapping object"};
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKeySC{this,"ScCablingKey","LArOnOffIdMapSC","SG Key of SC LArOnOffIdMapping object"};

  LArBadChannelMask m_bcMask;
  Gaudi::Property<std::vector<std::string> > m_problemsToMask{this,"ProblemsToMask",{}, "Bad-Channel categories to mask"};


  const LArOnlineID_Base* m_onlineHelper=nullptr;
  const CaloCell_Base_ID* m_caloCellId=nullptr;
  BooleanProperty m_testmode{this, "TestMode", false};
  BooleanProperty m_storeEmpty{this, "StoreEmpty", false};
  BooleanProperty m_dumpMphysMcali{this, "DumpMphysMcali", false};
  BooleanProperty m_normalizeCali{this, "NormalizeCali", false};
  BooleanProperty m_isSC{this, "isSC", false};
  
  StringArrayProperty m_keyCali{this, "KeyCaliList", {}};
  StringProperty m_keyPhys{this, "KeyPhys", "LArPhysWave"};
  StringProperty m_keyMphysMcali{this, "KeyMphysMcali", "LArMphysOverMcal"};
  StringProperty m_keyIdealPhys{this, "KeyIdealPhys", "LArPhysWaveHECIdeal"};
  StringProperty m_keyFcal{this, "KeyFcal", "FCALFromTB"};

  StringProperty m_groupingType{this, "GroupingType", "FeedThrough"};
  
  BooleanProperty m_useJOCaliPulseParams{this, "UseCaliPulseParamsFromJO", false};
  DoubleProperty m_Tcali{this, "Tcali", 450.};
  DoubleProperty m_Fstep{this, "Fstep", 0.07};
  
  BooleanProperty m_useJODetCellParams{this, "UseDetCellParamsFromJO", false};
  DoubleProperty m_Omega0{this, "Omega0", 0.};
  DoubleProperty m_Taur{this, "Taur", 0.};
  
  BooleanProperty m_isHEC{this, "isHEC", false};
  
  BooleanProperty m_useJOTdrift{this, "UseTdriftFromJO", false};
  DoubleArrayProperty m_Tdrift{this, "Tdrift", {420, 475, 475, 475}};
  BooleanProperty m_doubleTriangle{this, "UseDoubleTriangle", false};
  DoubleArrayProperty m_Tdrift2{this, "Tdrift2", {1200., 1200., 1200., 1200.}};
  DoubleArrayProperty m_wTriangle2{this, "WeightTriangle2", {0.01, 0.01, 0.01, 0.01}};
  
  BooleanProperty m_useJOPhysCaliTdiff{this, "UseTimeShiftFromJO", false};
  IntegerProperty m_timeShiftByIndex{this, "TimeShiftByIndex", 0};
  BooleanProperty m_timeShiftByHelper{this, "TimeShiftByHelper", false};
  BooleanProperty m_timeShiftByLayer{this, "TimeShiftByLayer", false};
  UnsignedIntegerArrayProperty m_TshiftLayer{this, "Tshift", {0, 0, 0, 0}};
  BooleanProperty m_timeShiftByFEB{this, "TimeShiftByFEB", false};
  IntegerProperty m_timeShiftGuardRegion{this, "TimeShiftGuardRegion", 0};
  

  void notFoundMsg(const HWIdentifier chid, const int gain, const char* value);
};

#endif
