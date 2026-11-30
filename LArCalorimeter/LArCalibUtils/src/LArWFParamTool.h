//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef LARWFPARAMTOOL_H
#define LARWFPARAMTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"

#include "GaudiKernel/ToolHandle.h"

#include "CaloIdentifier/CaloGain.h"
#include "LArRawConditions/LArWFParams.h"
#include "LArRawConditions/LArCaliWave.h"
#include "LArRawConditions/LArWaveHelper.h" 
#include "LArCabling/LArOnOffIdMapping.h"
#include <optional>

static const InterfaceID IID_LArWFParamTool("LArWFParamTool", 1 , 0); 

class LArOnlineID_Base;
class LArEM_ID;
class LArOnOffIdMapping;

class LArWFParamTool : public AthAlgTool
{

public: 

  enum {
    FailExtract = -999 ,
    DoExtract ,
    DefaultNotSet = 0
  } ;
  
  // Retrieve interface ID
  static const InterfaceID& interfaceID() { return IID_LArWFParamTool; }

  // constructor
  LArWFParamTool(const std::string& type, const std::string& name, const IInterface* parent ) ;
  
  // destructor 
  virtual ~LArWFParamTool(); 
  
  virtual StatusCode initialize();
  virtual StatusCode finalize(){return StatusCode::SUCCESS;}
  
  // this is supposed to be a quick test on cali waves, to flags those 
  // clearly problematic. but cuts must be tuned, so for the time being 
  // don't call this method!
  //unsigned checkStatus(const LArCaliWave &larCaliWave) const ;
  
			      
  StatusCode getLArWaveParams(const LArCaliWave& larCaliWave, 
			      const HWIdentifier chid, 
			      const CaloGain::CaloGain gain,
			      LArWFParams& wfParams,
                              const LArOnOffIdMapping *cabling,
			      std::optional<LArCaliWave>& omegaScan,
			      std::optional<LArCaliWave>& resOscill0,
			      std::optional<LArCaliWave>& resOscill1
			      ) const;
 
  
  enum { OK           = 0 ,
	 TooShort     = 1 ,
	 NotFilled    = 2 ,
	 LowStat      = 3 , 
	 Noisy        = 4 ,
	 Oscillating  = 5 
  } ;
  
private:

  static const double m_DEFAULT;
  static const double m_TINY;
  static const double m_SQRT_EPSILON;
  static const double m_EPSILON;


  struct WaveTiming_t {
    unsigned Tstart;
    unsigned Tpeak;
    unsigned Tcross;
    unsigned Tmin;
    //unsigned Ttail;
    double Amplitude;
  };

  const LArEM_Base_ID* m_emId = nullptr;
  const LArOnlineID_Base* m_onlineHelper = nullptr;

  LArWaveHelper m_wHelper;


  DoubleProperty m_Tshaper{this, "TShaper", 15.};  
 
  BooleanArrayProperty m_cosRespScan{this, "CosRespScan", {false, true, false, true}};
  DoubleArrayProperty m_omegamin{this, "Omega0Min", {0.01f, 0.10f, 0.10f, 0.10f}};
  DoubleArrayProperty m_omegamax{this, "Omega0Max", {1.00f, 0.33f, 0.20f, 0.33f}};
  UnsignedIntegerArrayProperty m_npoints{this, "NpointScan", {100, 100, 100, 100}};
  
  //AlgTool properties:
  BooleanArrayProperty m_storeResOscill{this, "StoreResOscill", {false, false, false, false}};
  UnsignedIntegerProperty m_NBaseline{this, "NBaseline", 0};
  BooleanProperty m_ShiftToStart{this, "ShiftToStart", false};
  BooleanProperty m_SubtractBaseline{this, "SubtractBaseline", false};
  BooleanProperty m_UseOmegaScanHelper{this, "UseOmegaScanHelper", false};
  BooleanProperty m_isSC{this, "isSC", false};
  IntegerArrayProperty m_TtailMin{this, "TtailMin", {0, 0, 0, 0}};
  IntegerArrayProperty m_TtailMax{this, "TtailMax", {0, 0, 0, 0}};
  IntegerArrayProperty m_DeltaTtail{this, "DeltaTtail", {100, 50, 0}}; 


  //Internal data structures
  struct waveRange_t {
    unsigned min;
    unsigned max;
  };

  struct omegaScanParams_t {
    bool cosRespScan;
    double omegamin;
    double omegamax;
    int Npoint; 
    double DeltaOmega;
    waveRange_t range;
  };


  WaveTiming_t timeExtr(LArWave& gCali) const;
  double expTail(const LArWave& gCali, const WaveTiming_t& wt) const;
  StatusCode GetFstep(const LArWave& gCali, LArWFParams& wfParams, const WaveTiming_t& wt) const;
  double fstepMin (const LArWave& gCali, double fstep, const double Tc, const unsigned Ttail) const;
  double dFstep (const LArWave& gCali, const double fstep, const double Tc, const unsigned Ttail) const ;
  static LArWave stepResp (const LArWave& gCali, const double fstep, const double Tc) ;
  static LArWave stepCorr(const LArWave& gCali, const double& fstep, const double& Tc) ;
  LArWave dstepRespDfstep (const LArWave& gCali, const double& fstep, const double& Tc) const ;
  static double dstepCorrDfstep (const double t, const double& fstep, const double& Tc ) ;
  static LArWave dstepCorrDfstep(const LArWave& gCali, const double& fstep, const double& Tcal ) ;
  StatusCode RTM_Omega0(const LArWave& gCali, const HWIdentifier chid, LArWFParams& wfParams, const WaveTiming_t& wt, const LArOnOffIdMapping *cabling, std::optional<LArCaliWave>& omegaScan) const;
  StatusCode RTM_Taur(const LArWave& gCali, LArWFParams& wfParams, const WaveTiming_t& wt) const;
  double logChi2CosRespShaper (const double omega, const LArWave& gCali, const LArWFParams& wf, const waveRange_t& range) const;
  double logChi2InjRespRes (const double taur, const LArWave& gCali, const LArWFParams& wf, const waveRange_t& range ) const ;
  LArWave cosRespShaper (const LArWave& gCali, const double& fstep, const double& tcal, const double& w, const double& tsh ) const ;
  static LArWave cosResp (const LArWave& gCali, const double& fstep, const double& tcal, const double& omega) ;
  static LArWave injRespRes (const LArWave& w, const double omega0, const double taur) ;
  static LArWave injCorr(const unsigned N, const double dt,const double omega0, const double taur) ;
  double omega0MinNum (double omegaMin, double omegaMax, const double tol,const LArWave& gCali, const LArWFParams& wf, const waveRange_t&) const;
  static LArWave cosCorr(const unsigned N, const double dt, const double fstep, const double tcal, const double omega) ;
  double taurMinNum (const double taurmin, const double taurmax, const double tol, const LArWave& gCali, const LArWFParams& wf,const waveRange_t&) const;

  double fminbr(double a, double b, const double tol, double (LArWFParamTool::*f)(double, const LArWave&, const LArWFParams&, const waveRange_t&) const, 
		const LArWave& gCali, const LArWFParams& wf, const waveRange_t& range) const; 

  unsigned checkStatus(const LArCaliWave &larCaliWave) const  ;

  omegaScanParams_t OmegaScanHelper(const Identifier id,  const  WaveTiming_t& wt) const;
  
 
};
#endif
