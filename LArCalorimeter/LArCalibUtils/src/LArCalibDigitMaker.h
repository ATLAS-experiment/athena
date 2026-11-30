/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARCALIBDIGITMAKER
#define LARCALIBDIGITMAKER
#include "AthenaBaseComps/AthAlgorithm.h"
#include "LArRecConditions/LArCalibLineMapping.h"
#include "CLHEP/Units/SystemOfUnits.h"
#include <vector>
#include <string>

class LArCalibDigitMaker : public AthAlgorithm
{
 public:
  using AthAlgorithm::AthAlgorithm;

  ~LArCalibDigitMaker();

  //standart algorithm methods
  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode finalize(){return StatusCode::SUCCESS;}
 private:
  SG::ReadCondHandleKey<LArCalibLineMapping> m_calibMapKey{this,"CalibMapKey","LArCalibLineMap","SG Key of calib line mapping object"};
  SG::ReadCondHandleKey<LArCalibLineMapping> m_calibMapSCKey{this,"CalibMapSCKey","LArCalibIdMapSC","SG Key of calib line mapping object"};
  StringArrayProperty m_keylist{this, "KeyList", {}};
  Gaudi::Property<std::vector<std::vector<double>>> m_vPattern{this, "Pattern", {}};
  Gaudi::Property<std::vector<std::vector<double>>> m_vDAC{this, "DAC", {}};
  UnsignedIntegerArrayProperty m_vDelay{this, "Delay", {}};
  IntegerArrayProperty m_nPatterns{this, "nPattern", {}};
  Gaudi::Property<std::vector<std::vector<double>>> m_vBoardIDs{this, "BoardIDs", {}};
  UnsignedIntegerProperty m_nTrigger{this, "NTrigger", 0};
  DoubleProperty m_delayScale{this, "DelayScale", (25./240.)*CLHEP::ns};
  BooleanProperty m_dontRun{this, "DontRun", false};
  BooleanProperty m_isSC{this, "isSC", false};
  int m_eventNb = 0;
  BooleanProperty m_skipDuplicates{this, "skipDuplicates", false};
  std::vector<HWIdentifier> m_pulsedChids;
};

#endif
