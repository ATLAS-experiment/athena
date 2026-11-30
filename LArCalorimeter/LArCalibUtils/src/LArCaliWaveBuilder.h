//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef LARCALIWAVEBUILDER_H
#define LARCALIWAVEBUILDER_H

#include "GaudiKernel/ToolHandle.h"
#include "AthenaBaseComps/AthAlgorithm.h"


#include <vector>
#include <string>
#include <map>

#include "LArRawConditions/LArCaliWaveContainer.h"
#include "LArRawConditions/LArCalibParams.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "LArRecConditions/LArCalibLineMapping.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "CLHEP/Units/SystemOfUnits.h"


class ILArPedestal;

class LArCaliWaveBuilder : public AthAlgorithm
{
 public:
  using AthAlgorithm::AthAlgorithm;
  ~LArCaliWaveBuilder();

  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  virtual StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}
    
 private:
  
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this,"CablingKey","LArOnOffIdMap","SG Key of LArOnOffIdMapping object"};
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKeySC{this,"ScCablingKey","LArOnOffIdMapSC","SG Key of SC LArOnOffIdMapping object"};
  SG::ReadCondHandleKey<LArCalibLineMapping> m_calibMapKey{this,"CalibLineKey","LArCalibLineMap","SG Key of calib. line mapping object"};
  SG::ReadCondHandleKey<ILArPedestal> m_pedKey{this,"PedestalKey","Pedestal","SG Key of pedestal object"};

  BooleanProperty m_useAccumulatedDigits{this, "UseAccumulatedDigits", true};
  StatusCode executeWithAccumulatedDigits(const LArCalibParams* calibParams, const LArCalibLineMapping* clcabling );
  StatusCode executeWithStandardDigits(const LArCalibParams* calibParams, const LArCalibLineMapping* clcabling);
  
  std::vector<std::string> m_keylist;
  StringArrayProperty m_keylistproperty{this, "KeyList", {}};
  StringProperty m_keyoutput{this, "KeyOutput", "LArCaliWave"};
  StringProperty m_groupingType{this, "GroupingType", "ExtendedFeedThrough"};

  // Intermediate caching objects
  typedef std::map<int, LArCaliWave>      WaveMap;
  typedef LArConditionsContainer<WaveMap> WaveContainer;
  WaveContainer m_waves;

  // Pedestal subtraction
  BooleanProperty m_pedSub{this, "SubtractPed", true};
  UnsignedIntegerProperty m_baseline{this, "NBaseline", 1};

  // Reco also unpulsed and saturated cells ?
  BooleanProperty m_recAll{this, "RecAllCells", false};
  
  // Running on cells or supercells?
  BooleanProperty m_isSC{this, "isSC", false};
  
  //used to store different waves for different HEC calib lines
  BooleanProperty m_useDacAndIsPulsedIndex{this, "UseDacAndIsPulsedIndex", false};

  // Saturation check
  IntegerProperty m_ADCsatur{this, "ADCsaturation", 0};

  // Empty phases (missing files) check
  BooleanProperty m_checkEmptyPhases{this, "CheckEmptyPhases", false};

  const LArOnlineID_Base*   m_onlineID{nullptr};
  
  unsigned m_event_counter{0};
  IntegerProperty m_NStep{this, "NSteps", 24};
  FloatProperty m_SamplingPeriod{this, "SamplingPeriod", 1./(40.08*CLHEP::megahertz)};
  float    m_dt{0};

  uint16_t m_fatalFebErrorPattern{0xffff};

  IntegerProperty m_usePatt{this, "UsePattern", -1};
  BooleanProperty m_useParams{this, "UseParams", false};
  BooleanProperty m_useParamsSel{this, "UseParamsSel", false};
  IntegerProperty m_NSubStep{this, "NumSubStep", 1};
};  

#endif
