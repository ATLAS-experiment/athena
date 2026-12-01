//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef LARPHYSWAVEHECTOOL_H
#define LARPHYSWAVEHECTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"

#include "LArRawConditions/LArWFParams.h"
#include "LArRawConditions/LArCaliWave.h"
#include "LArRawConditions/LArPhysWave.h"
#include "LArRawConditions/LArWaveHelper.h"

#include "CxxUtils/checker_macros.h"

// includes from calib2physHEC.h:
#include <stdio.h>
#include <math.h>
#include <Rtypes.h>
#include <TSpline.h>
#include <TF1.h>
#include <TFile.h>
#include <TMinuit.h>
#include <TROOT.h>
#include <TApplication.h>
#include <TProfile.h>
#include <TGraphErrors.h>
#include <TGraph.h>
#include <iostream>
#include <vector>

static const InterfaceID IID_LArPhysWaveHECTool("LArPhysWaveHECTool", 1 , 0); 

class ATLAS_NOT_THREAD_SAFE LArPhysWaveHECTool : public AthAlgTool
{
 public: 

  // Retrieve interface ID
  static const InterfaceID& interfaceID() { return IID_LArPhysWaveHECTool; }

  LArPhysWaveHECTool(const std::string& type, const std::string& name,
		 const IInterface* parent ) ;

  virtual ~LArPhysWaveHECTool(); 

  virtual StatusCode initialize();
  virtual StatusCode finalize(){return StatusCode::SUCCESS;}

 
  StatusCode makeLArPhysWaveHEC(LArWFParams& wfParams, LArCaliWave &caliWave,
			       LArPhysWave & predLArPhysWave, const LArPhysWave & LArIdealPhysWave,
			       float & MphysMcali, const HWIdentifier& chid, const int gain, 
			       int & LArPhysWaveFlag);

//   StatusCode makeLArPhysWaveHEC(const LArWFParams &, const LArCaliWave &,
//   			     int region, int layer,
// 			     LArPhysWave & predLArPhysWave,
// 			     float & MphysMcali, const HWIdentifier& chid, 
// 				unsigned gain, int & LArPhysWaveFlag);

  //double MphysMcali() const { return m_MphysMcali ; }
  
 private:
  static const int DEFAULT ;
  //LArCaliWave m_gCali;
  //LArPhysWave m_gPhys;
  const LArPhysWave* m_gIdealPhys = nullptr;	
  
  const LArOnlineID_Base* m_onlineHelper = nullptr;
  //  bool m_verb;
  //int m_region, m_layer ;
  BooleanProperty m_normalizeCali{this, "NormalizeCali", false};
  BooleanProperty m_timeOriginShift{this, "TimeOriginShift", false};
  BooleanProperty m_subtractBaseline{this, "SubtractBaseline", true};
  BooleanProperty m_isSC{this, "isSC", false};

  DoubleProperty m_TcalMin{this, "TcalMin", 370};
  DoubleProperty m_TcalMax{this, "TcalMax", 490};
  DoubleProperty m_TcalAverage{this, "TcalAverage", 422.2};
  DoubleProperty m_FstepMin{this, "FstepMin", 0.02};
  DoubleProperty m_FstepMax{this, "FstepMax", 0.1};
  DoubleProperty m_FstepAverage{this, "FstepAverage", 0.068};

  //  std::vector<bool> m_injPointCorrLayer, m_injPointUseTauR ;
  
  double m_Omega0 = 0.0, m_Taur = 0.0;
  unsigned m_Tstart = 0U;
  DoubleProperty m_MinAmp{this, "MinAmplitude", 100.};
  //void predict_phys_HEC(const HWIdentifier& chid, unsigned gain);
  void predict_phys_HEC(LArWFParams& wfParams, LArCaliWave &caliWave,
			LArPhysWave & predLArPhysWave,
			float & MphysMcali, const HWIdentifier& chid, const int gain);

  TF1* CaliWave2PhysWaveHEC(TProfile *pcal, Double_t *par, double *parCL, TF1 *& deriv,Bool_t uset0, Bool_t norm, int adc,  Double_t *xmax ,bool gsl_flag);
  
  //Double_t DTp(Double_t *tt, Double_t *par);
  //Double_t Tp(Double_t *tt, Double_t *par);
  //Double_t Tp_gsl(Double_t *tt, Double_t *par);
  //Double_t Tp4_gsl(Double_t t);
  //Double_t Tp5_gsl(Double_t t);
};

#endif
