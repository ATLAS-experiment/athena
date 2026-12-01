//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef LARPHYSWAVESHIFTER_H
#define LARPHYSWAVESHIFTER_H

#include "AthenaBaseComps/AthAlgorithm.h"


#include "LArRawConditions/LArPhysWave.h"
#include "LArRawConditions/LArPhysWaveContainer.h"
#include "LArRawConditions/LArFEBTimeOffset.h"
#include "LArPhysWaveTool.h" 

#include <vector>
#include <string>

class LArPhysWaveShifter : public AthAlgorithm
{
 public:
 
  using AthAlgorithm::AthAlgorithm;

  ~LArPhysWaveShifter();

  //standard algorithm methods
  StatusCode initialize() {return StatusCode::SUCCESS;} 
  StatusCode execute(const EventContext&) {return StatusCode::SUCCESS;}
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}
 
 private:

  const LArOnlineID_Base* m_onlineHelper{nullptr};
  
  StringArrayProperty m_keylist{this, "KeyList", {}};
  StringProperty m_keyout{this, "KeyOutput", "LArPhysWave"};
  
  BooleanProperty m_compTimeShiftByFEB{this, "ComputeTimeShiftByFEB", false};
  UnsignedIntegerProperty m_modeTimeShiftByFEB{this, "TimeShiftByFEBMode", 3};
  StringProperty m_fileTimeShiftByFEB{this, "TimeShiftByFEBDumpFile", "TimeShiftFEB.py"};
  BooleanProperty m_dumpTimeShiftByFEB{this, "TimeShiftByFEBDump", false};
  StatusCode  ComputeTimeShiftByFEB(unsigned mode);
  LArFEBTimeOffset* m_larFEBTstart{nullptr};

  IntegerProperty m_timeShiftByIndex{this, "TimeShiftByIndex", 0};
  BooleanProperty m_timeShiftByHelper{this, "TimeShiftByHelper", false};
  std::vector<unsigned int> m_TshiftLayer;
  BooleanProperty m_timeShiftFromPeak{this, "TimeShiftFromPeak", false};
  IntegerProperty m_nIndexFromPeak{this, "NindexFromPeak", 0, "Number of data points before the peak"};
  IntegerProperty m_nDelays{this, "Ndelays", 24, "Number of Delay steps between two ADC samples"};
  IntegerProperty m_nSamplings{this, "Nsamplings", 3, "Number of ADC samples before the peak"};
  BooleanProperty m_timeShiftByFEB{this, "TimeShiftByFEB", false};
  IntegerProperty m_timeShiftGuardRegion{this, "TimeShiftGuardRegion", 0};
  BooleanProperty m_usePhysCaliTdiff{this, "UsePhysCaliTdiff", true};
  BooleanProperty m_isSC{this, "isSC", false};

  BooleanProperty m_timeShiftOffset{this, "TimeShiftOffset", false};
  FloatProperty m_timeShiftOffsetValue{this, "TimeShiftOffsetValue", 0.};

  // Grouping type
  StringProperty m_groupingType{this, "GroupingType", "ExtendedSubDetector"};
  StringProperty m_totalShiftsKey{this, "OutputShiftsKey", ""};
  StringProperty m_cellByCellShiftsKey{this, "CellByCellShiftsKey", ""};
};

#endif
