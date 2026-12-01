//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/**
 * @file  LArBadChannelHunter.h
 * @author Walter Lampl <walter.lampl @cern.ch>
 * @date Apr 2008
 * @brief Algorithm to find funny channels in LAr
 */


#ifndef LARBADCHANNELHUNTER_H
#define LARBADCHANNELHUNTER_H
 
#include <vector>
#include <string>

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "CaloIdentifier/CaloGain.h"
#include "CxxUtils/checker_macros.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "LArRecConditions/LArBadChannelCont.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "LArRecConditions/LArCalibLineMapping.h"

class LArOnlineID;
class CaloCell_ID;

class LArBadChannelHunter:public AthAlgorithm {
 
public:
  /** 
   * @brief Regular algorithm constructor
   */
  using AthAlgorithm::AthAlgorithm;

  /** 
    * @brief Destructor
    */
  ~LArBadChannelHunter() {};

 /**
   * @brief Standard initialization method.
   */
  virtual StatusCode initialize() override;

  /**
    * @brief Standard execute method
    * This method has to be emtpy since all the job is done in finalize
    */
  virtual StatusCode execute(const EventContext&) override {return StatusCode::SUCCESS;}

  /**
    * @brief Standard stop method
    */
  virtual StatusCode stop ATLAS_NOT_THREAD_SAFE () override;

  //void findFailedPatterns();

private:

  const LArOnlineID* m_onlineId{nullptr};
  const CaloCell_ID* m_caloId{nullptr};

  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this,"CablingKey","LArOnOffIdMap","SG Key of LArOnOffIdMapping object"};
  SG::ReadCondHandleKey<LArBadChannelCont> m_BCKey{this, "BadChanKey", "LArBadChannel", "SG bad channels key"};
  SG::ReadCondHandleKey<LArCalibLineMapping>  m_CLKey{this, "CalibLineKey", "LArCalibLineMap", "SG calib line key"};

  StringProperty m_pedKey{this, "PedestalKey", "", "Key of the pedestal container"};
  StringProperty m_caliWaveKey{this, "CaliWaveKey", "", "Key of the CaliWave container"};
  StringProperty m_outFileName{this, "OutFileName", "", "File for text output"};
  BooleanProperty m_outOnlyNew{this, "OutOnlyNew", false, "remove all known bad channels in output list"};
  StringProperty m_avgTypeProp{this, "AverageType", "FEB", "Reference options: average over 'FEB' or 'PHI'"};
  BooleanProperty m_undoCorr{this, "UndoCorrections", false, "go back to unpatched values for cali-waves"};
  StringProperty m_cutType{this, "CutType", "SIG", "Cut criteria: bad if deviation > X 'SIG' (sigma) or 'PER' (percent)"};
  FloatProperty m_recalcPer{this, "RecalcPer", 0.03, "Condition cuts to do recalculation, <=0 means NO recalculation"};

  //Threshold properties:
  FloatProperty m_lowNoiseThHG{this, "LowNoiseThresholdHG", 6.0, "Channels with pedestal rms x sigma or percent above average are tagged 'low noise' (in high gain) "};
  FloatProperty m_lowNoiseThMG{this, "LowNoiseThresholdMG", 6.0, "Channels with pedestal rms x sigma or percent above average are tagged 'low noise' (in medium gain) "};
  FloatProperty m_lowNoiseThLG{this, "LowNoiseThresholdLG", 6.0, "Channels with pedestal rms x sigma or percent above average are tagged 'low noise' (in low gain) "};

  FloatProperty m_highNoiseThHG{this, "HighNoiseThresholdHG", 50.0, "Channels with pedestal rms x sigma or percent above average are tagged 'High noise' (in high gain) "};
  FloatProperty m_highNoiseThMG{this, "HighNoiseThresholdMG", 50.0, "Channels with pedestal rms x sigma or percent above average are tagged 'High noise' (in medium gain) "};
  FloatProperty m_highNoiseThLG{this, "HighNoiseThresholdLG", 50.0, "Channels with pedestal rms x sigma or percent above average are tagged 'High noise' (in low gain) "};

  FloatProperty m_amplThHG{this, "DeadThresholdAmpHG", 60.0, "Channels with amplitudes x sigma or percent above the average are tagged as 'deadReadout' or 'deadCalib' (H gain)"};
  FloatProperty m_amplThMG{this, "DeadThresholdAmpMG", 60.0, "Channels with amplitudes x sigma or percent above the average are tagged as 'deadReadout' or 'deadCalib' (M gain)"};
  FloatProperty m_amplThLG{this, "DeadThresholdAmpLG", 60.0, "Channels with amplitudes x sigma or percent above the average are tagged as 'deadReadout' or 'deadCalib' (L gain)"};

  FloatProperty m_distampThHG{this, "DistortThresholdAmpHG", 5.0, "Channels with a width x sigma or percent above the average are tagged as 'distorted' (H gain)"};
  FloatProperty m_distampThMG{this, "DistortThresholdAmpMG", 5.0, "Channels with a width x sigma or percent above the average are tagged as 'distorted' (M gain)"};
  FloatProperty m_distampThLG{this, "DistortThresholdAmpLG", 5.0, "Channels with a width x sigma or percent above the average are tagged as 'distorted' (L gain)"};

  FloatProperty m_widThHG{this, "DeadThresholdWidHG", 100.0, "Channels with a width x sigma or percent above the average are tagged as 'deadReadout' or 'deadCalib' (H gain)"};
  FloatProperty m_widThMG{this, "DeadThresholdWidMG", 100.0, "Channels with a width x sigma or percent above the average are tagged as 'deadReadout' or 'deadCalib' (M gain)"};
  FloatProperty m_widThLG{this, "DeadThresholdWidLG", 100.0, "Channels with a width x sigma or percent above the average are tagged as 'deadReadout' or 'deadCalib' (L gain)"};

  FloatProperty m_distwidThHG{this, "DistortThresholdWidHG", 4.0, "Channels with a width x sigma or percent above the average are tagged as 'distorted' (H gain)"};
  FloatProperty m_distwidThMG{this, "DistortThresholdWidMG", 4.0, "Channels with a width x sigma or percent above the average are tagged as 'distorted' (M gain)"};
  FloatProperty m_distwidThLG{this, "DistortThresholdWidLG", 4.0, "Channels with a width x sigma or percent above the average are tagged as 'distorted' (L gain)"};

  FloatProperty m_tmaxampThHG{this, "DistortThresholdTmaxHG", 5.0, "Distorted with a TamxAmpl x sigma or percent above the average are tagged as 'distorted' (H gain)"};
  FloatProperty m_tmaxampThMG{this, "DistortThresholdTmaxMG", 5.0, "Distorted with a TamxAmpl x sigma or percent above the average are tagged as 'distorted' (M gain)"};
  FloatProperty m_tmaxampThLG{this, "DistortThresholdTmaxLG", 5.0, "Distorted with a TamxAmpl x sigma or percent above the average are tagged as 'distorted' (L gain)"};

  //Thresholds (filled from the properties above in initialize):
  float m_lowNoiseTh[CaloGain::LARNGAIN]{};
  float m_highNoiseTh[CaloGain::LARNGAIN]{};
 
  float m_amplTh[CaloGain::LARNGAIN]{};
  float m_widTh[CaloGain::LARNGAIN]{};
  float m_distwidTh[CaloGain::LARNGAIN]{};
  float m_distampTh[CaloGain::LARNGAIN]{};
  float m_tmaxampTh[CaloGain::LARNGAIN]{};
  enum AvgType {
    FEB,
    PHI
  };

  AvgType m_avgType{FEB};


  const std::string channelDescription(const HWIdentifier& chid, const LArOnOffIdMapping *cabling, const unsigned gain=99) const;

  unsigned getSymId(const HWIdentifier, const LArOnOffIdMapping *cabling) const;

  class Average {
  public:
    float m_avPedRMS[CaloGain::LARNGAIN]{}; 
    float m_avPedRMSSD[CaloGain::LARNGAIN]{}; 
    unsigned m_nPed[CaloGain::LARNGAIN]{}; 
    float m_avAmpl[CaloGain::LARNGAIN]{};
    float m_avAmplSD[CaloGain::LARNGAIN]{};
    unsigned m_nAmpls[CaloGain::LARNGAIN]{};
    float m_avWid[CaloGain::LARNGAIN]{};
    float m_avWidSD[CaloGain::LARNGAIN]{};
    unsigned m_nWids[CaloGain::LARNGAIN]{};
    float m_avTmax[CaloGain::LARNGAIN]{};
    float m_avTmaxSD[CaloGain::LARNGAIN]{};
    unsigned m_nTmaxs[CaloGain::LARNGAIN]{};

    std::vector<float> m_vmedTmax[CaloGain::LARNGAIN];
    std::vector<float> m_vmedWid[CaloGain::LARNGAIN];
    std::vector<float> m_vmedAmpl[CaloGain::LARNGAIN];
    std::vector<float> m_vmedPedRMS[CaloGain::LARNGAIN];
    float m_medTmax[CaloGain::LARNGAIN]{};	
    float m_medWid[CaloGain::LARNGAIN]{};
    float m_medAmpl[CaloGain::LARNGAIN]{};
    float m_medPedRMS[CaloGain::LARNGAIN]{};
    Average();
    void finish(float); 
  };

  class CellData {
  public:
    HWIdentifier m_chid;
    float m_ampl;
    float m_wid;
    float m_tmax;	
    float m_pedRMS[3];
    CellData() : m_ampl(-1.) {
      m_wid	 =-1.;
      m_tmax	 =-1.; 		
      m_pedRMS[0]=-1.;
      m_pedRMS[1]=-1.;
      m_pedRMS[2]=-1.;
    }
  };
};



#endif

