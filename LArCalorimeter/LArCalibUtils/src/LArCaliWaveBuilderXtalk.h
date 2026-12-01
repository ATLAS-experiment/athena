/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/************************************************************

 This algorithm produces a LArCaliWaveContainer
 out of a LArCalibDigitContainer. They key of the
 containers that are to be processed  is defined 
 by the jobOption 'KeyList'. The resulting 
 containers are put in the DetectorStore with the 
 same keys. 

 This algorithm was largely inspired from the LArCaliWaveBuilder
 algorithm; it however allows to reconstruct channels
 that were not pulsed,in order to study cross talk
 The definition of the desired pattern is given in the job
 options

 Different calibration pattern are available : 
  - EM Barrel : StripSingle[1-4] / MiddleSingle[1-8] / BackSingle[1-4]
  - EM Endcap : StripSingle[1-4] / MiddleSingle[1-4] / BackSingle[1-4]
    and MiddleSingle[1-4] / BackSingle[1-4] for inner wheel
 For EM endcap special crates studies, set SpecialCrate to true and
 SpecialRegion to InnerWheel or OuterWheel.

 FeedthroughPul is used to find the relevant calibration pattern. Empty
 ntuples/histograms may be produced with badly set FeedthroughPul, or if
 there are bad channels or disconnected FEBs in FeedthroughPul.


 NB.
 Currently the calibration patterns are tested for one particular channel,
 hard-coded in initializeCabling(), and taken in the feed-through FeedthroughPul.
 The algorithm should be runnned for each calibration pattern and each
 subdetectors.
 This could, for example, be improved by:
  (1) Using directly calibration line channels to detect the pattern. This 
      would avoid to specify, and look at, a particular feed-through.
      One could also set dynamicaly the different patterns, with job options
      (for example in the same way that they are set for calibration runs: 
      four words of 32 bits).
  (2) Create one LArCaliWaveContainer per pattern (gathered inside a vector 
      for exemple). This should permit to reconstruct all patterns in one pass.


************************************************************/

#ifndef LARCALIWAVEBUILDERXTALK_H
#define LARCALIWAVEBUILDERXTALK_H
#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "LArRawEvent/LArAccumulatedCalibDigitContainer.h"
#include "LArRawConditions/LArCaliWaveContainer.h"
#include "LArIdentifier/LArOnlineID.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "LArRecConditions/LArCalibLineMapping.h"
#include "StoreGate/ReadCondHandleKey.h"


#include "LArElecCalib/ILArPedestal.h"
#include "CaloIdentifier/LArEM_ID.h"

#include "CLHEP/Units/SystemOfUnits.h"
#include <vector>
#include <string>
#include <map>

class LArCaliWaveBuilderXtalk : public AthAlgorithm
{
 public:
  using AthAlgorithm::AthAlgorithm;
  ~LArCaliWaveBuilderXtalk();

  //standard algorithm methods
  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode stop();
  StatusCode finalize(){ return StatusCode::SUCCESS;}

 private:

  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this, "OnOffMap", "LArOnOffIdMap", "SG key for mapping object"};
  SG::ReadCondHandleKey<LArCalibLineMapping>  m_CLKey{this, "CalibLineKey", "LArCalibLineMap", "SG calib line key"};

  StatusCode initializeCabling(const LArOnOffIdMapping* cabling, const LArCalibLineMapping *clCont);
  
  std::vector<std::string> m_keylist;
  StringArrayProperty m_keylistproperty{this, "KeyList", {}};
  StringProperty m_keyoutput{this, "KeyOutput", "LArCaliWave"};
  StringProperty m_groupingType{this, "GroupingType", "ExtendedFeedThrough"};

  // Intermediate caching objects
  typedef std::map<int, LArCaliWave>      WaveMap;
  typedef LArConditionsContainer<WaveMap> WaveContainer;
  WaveContainer   m_waves;

  const LArOnlineID*   m_onlineHelper{nullptr};

  std::vector<HWIdentifier> m_CalibLineHW;

  IntegerProperty m_feedthroughNumber{this, "FeedthroughPul", 1};	// FT which is used to check the calibration pattern
  int 	   m_posOrNeg{0};		// A/C side
  int 	   m_barrelEndcap{0};	// Barrel / Endcap

  StringProperty m_calibPattern{this, "CalibPattern", "StripSingle1"};  
  StringProperty m_partition{this, "PartitionPulsed", ""};

  BooleanProperty m_isSpecialCrate{this, "SpecialCrate", false};		// for special crates
  StringProperty m_emecSpecialRegion{this, "SpecialRegion", "OuterWheel"};	// OuterWheel / InnerWheel
  bool m_isInnerWheel{false};			// for EMEC inner wheel

  unsigned m_event_counter{0}; 
  IntegerProperty m_NStep{this, "NSteps", 24}; 
  FloatProperty m_SamplingPeriod{this, "SamplingPeriod", 1./(40.08*CLHEP::megahertz)};
  float    m_dt{0};
  IntegerProperty m_ADCsatur{this, "ADCsaturation", 0};		// Saturation check

  IntegerProperty m_cutOnSample{this, "CutOnSample", 0};	// Cut waves (0 = no cut)
};  

#endif

