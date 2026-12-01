/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//01/2009: T. Guillemin
//This algorithm predicts the relative times of the physics pulses 
//from the calibration pulses and the complete readout path
#ifndef LARCALIBUTILS_LARTIMEPHYSPREDICTION_H
#define LARCALIBUTILS_LARTIMEPHYSPREDICTION_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/INTupleSvc.h"
#include "GaudiKernel/NTuple.h"
#include "GaudiKernel/ITHistSvc.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "LArRecConditions/LArCalibLineMapping.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "CaloDetDescr/CaloDetDescrManager.h"

class CaloDepthTool;
class ITHistSvc;

class LArTimePhysPrediction : public AthAlgorithm
{

 public:

  using AthAlgorithm::AthAlgorithm;
  ~LArTimePhysPrediction();

  //standard algorithm methods
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext&) override { return StatusCode::SUCCESS; }
  virtual StatusCode stop() override;
  
 private:
  
  ServiceHandle<ITHistSvc> m_thistSvc{this,"THistSvc","THistSvc"};
  StringProperty m_keyoutput{this, "KeyOutput", "LArPhysCaliTdiff"};
  StringProperty m_keyinput{this, "KeyInput", "LArCaliWave"};
  StringProperty m_groupingType{this, "GroupingType", "SubDetector"};
  std::string m_CaloDepth;
  CaloDepthTool*  m_CaloDepthTool{nullptr};
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this,"CablingKey","LArOnOffIdMap","SG Key of LArOnOffIdMapping object"};
  SG::ReadCondHandleKey<LArCalibLineMapping> m_calibMapKey{this,"CalibMapKey","LArCalibLineMap","SG Key of calib line mapping object"};
  SG::ReadCondHandleKey<CaloDetDescrManager> m_caloMgrKey { this
      , "CaloDetDescrManager"
      , "CaloDetDescrManager"
      , "SG Key for CaloDetDescrManager in the Condition Store" };

  IntegerProperty m_nchannels_max{this, "nchannels_max", 1000000};
  Gaudi::Property<std::vector<std::vector<double>>> m_vLCalib_EMB{this, "vLCalib_EMB", {}};
  DoubleArrayProperty m_vEtaMin_EMB{this, "vEtaMin_EMB", {}};
  DoubleArrayProperty m_vEtaMax_EMB{this, "vEtaMax_EMB", {}};
  DoubleProperty m_vLCalib_EMEC{this, "vLCalib_EMEC", 0};
  DoubleProperty m_vLCalib_HEC{this, "vLCalib_HEC", 0};
  Gaudi::Property<std::vector<std::vector<double>>> m_vLSignal_EMB{this, "vLSignal_EMB", {}};
  DoubleProperty m_vLSignal_EMEC{this, "vLSignal_EMEC", 0};
  DoubleProperty m_vLSignal_HEC{this, "vLSignal_HEC", 0};
  DoubleArrayProperty m_vLSignal_FCAL{this, "vLSignal_FCAL", {}};
  Gaudi::Property<std::vector<std::vector<double>>> m_vDeltaTTC_EMB{this, "vDeltaTTC_EMB", {}};
  Gaudi::Property<std::vector<std::vector<double>>> m_vDeltaTTC_EC{this, "vDeltaTTC_EC", {}};
  Gaudi::Property<std::vector<std::vector<double>>> m_vDeltaTTC_ECC_SPEC{this, "vDeltaTTC_ECC_SPEC", {}};
  Gaudi::Property<std::vector<std::vector<double>>> m_vDeltaTTC_ECA_SPEC{this, "vDeltaTTC_ECA_SPEC", {}};
  DoubleProperty m_sCalib{this, "sCalib", 5.5};
  DoubleProperty m_sSignal{this, "sSignal", 5.5};
  DoubleProperty m_sPig{this, "sPig", 5.5};
  DoubleProperty m_sLTP{this, "sLTP", 5.5};
  
  //Ntuple pointer
  NTuple::Tuple* m_nt{nullptr};
  //Ntuple variables
  NTuple::Item<long> m_Chid;
  NTuple::Item<long> m_Channel;
  NTuple::Item<long> m_CalibLine;
  NTuple::Item<long> m_is_lar_em;
  NTuple::Item<long> m_is_lar_hec;
  NTuple::Item<long> m_is_lar_fcal;
  NTuple::Item<long> m_pos_neg;
  NTuple::Item<long> m_barrel_ec;
  NTuple::Item<long> m_FT;
  NTuple::Item<long> m_slot;
  NTuple::Item<long> m_FEBid;
  NTuple::Item<long> m_eta;
  NTuple::Item<long> m_phi;
  NTuple::Item<long> m_layer;
  NTuple::Item<double> m_real_eta;
  NTuple::Item<double> m_real_phi;
  NTuple::Item<double> m_t0;
  NTuple::Item<double> m_tcali; 
  NTuple::Item<double> m_tCalibPredicted;
  NTuple::Item<double> m_CalibCables;
  NTuple::Item<double> m_SignalCables;
  NTuple::Item<double> m_TOF;
  NTuple::Item<double> m_DeltaTTC;
  NTuple::Item<double> m_tPhysPredicted;
};

#endif
