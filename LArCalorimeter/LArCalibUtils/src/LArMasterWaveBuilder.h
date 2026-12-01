//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef LARMASTERWAVEBUILDER_H
#define LARMASTERWAVEBUILDER_H

#include "AthenaBaseComps/AthAlgorithm.h"


#include "StoreGate/ReadCondHandleKey.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "LArRecConditions/LArCalibLineMapping.h"

#include <vector>
#include <string>

class LArWave;
class LArWaveHelper;
class LArCaliWave;

class LArMasterWaveBuilder : public AthAlgorithm {
public:
  using AthAlgorithm::AthAlgorithm;

  ~LArMasterWaveBuilder();

  //standard algorithm methods
  StatusCode initialize() ;
  StatusCode execute(const EventContext&) {return StatusCode::SUCCESS;} //empty method
  StatusCode stop() ;
  StatusCode finalize() {return StatusCode::SUCCESS;}

  StatusCode perMWCal(const std::vector<LArCaliWave*>, LArWave &mwfWave, LArWave &intrWave);

private:

  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this,"CablingKey","LArOnOffIdMap","SG Key of LArOnOffIdMapping object"};
  SG::ReadCondHandleKey<LArCalibLineMapping>  m_CLKey{this, "CalibLineKey", "LArCalibLineMap", "SG calib line key"};

  double diffWave(const LArCaliWave& w1, const LArCaliWave& w2, int& tbin, bool normPeak) const ;
  double diffWave(const LArCaliWave& w1, const LArCaliWave& w2, bool normPeak) const ;
  
  LArWaveHelper* m_waveHelper{nullptr};

  StringProperty m_keyinput{this, "KeyInput", "LArCaliWave"};
  StringProperty m_keyoutput{this, "KeyOutput", "LArMasterWave"};
  
  // Grouping type
  StringProperty m_groupingType{this, "GroupingType", "FeedThrough"};
  
  IntegerProperty m_ADCsatur{this, "ADCsaturation", 0};
  IntegerProperty m_DACmin{this, "DACminimum", 0};
  BooleanProperty m_timeShift{this, "TimeShift", false};
  BooleanProperty m_normalize{this, "Normalize", false};
  BooleanProperty m_diffWaveNormPeak{this, "DiffWaveNormPeak", false};
  BooleanProperty m_buildMWoneDAC{this, "BuildMWwithOneDAC", false};
  BooleanProperty m_listAllAnalysedChannels{this, "ListAllAnalysedChannels", false};
  DoubleProperty m_linearityTolerance{this, "LinearityTolerance", 0};

  UnsignedIntegerArrayProperty m_dacMinLayer0{this, "DACMinPS", {}};
  UnsignedIntegerArrayProperty m_dacMinLayer1{this, "DACMinStrips", {}};
  UnsignedIntegerArrayProperty m_dacMinLayer2{this, "DACMinMiddle", {}};
  UnsignedIntegerArrayProperty m_dacMinLayer3{this, "DACMinBack", {}};
  
  UnsignedIntegerArrayProperty m_dacMaxLayer0{this, "DACMaxPS", {}};
  UnsignedIntegerArrayProperty m_dacMaxLayer1{this, "DACMaxStrips", {}};
  UnsignedIntegerArrayProperty m_dacMaxLayer2{this, "DACMaxMiddle", {}};
  UnsignedIntegerArrayProperty m_dacMaxLayer3{this, "DACMaxBack", {}};

};

#endif
