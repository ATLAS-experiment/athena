//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef LARPHYSWAVETOOL_H
#define LARPHYSWAVETOOL_H

#include "AthenaBaseComps/AthAlgTool.h"

#include "LArRawConditions/LArWFParams.h"
#include "LArRawConditions/LArCaliWave.h"
#include "LArRawConditions/LArPhysWave.h"
#include "LArRawConditions/LArWaveHelper.h"

static const InterfaceID IID_LArPhysWaveTool("LArPhysWaveTool", 1 , 0); 

class LArPhysWaveTool : public AthAlgTool
{
 public: 

  // Retrieve interface ID
  static const InterfaceID& interfaceID() { return IID_LArPhysWaveTool; }

  LArPhysWaveTool(const std::string& type, const std::string& name,
	 	  const IInterface* parent ) ;

  virtual ~LArPhysWaveTool(); 

  virtual StatusCode initialize(){return StatusCode::SUCCESS;}
  virtual StatusCode finalize(){return StatusCode::SUCCESS;}

  StatusCode makeLArPhysWave(const LArWFParams &, const LArCaliWave &,
  			     int region, int layer,
			     LArPhysWave & predLArPhysWave,
			     float & MphysMcali) const;


 private:

  BooleanProperty m_injPointCorr{this, "InjPointCorr", false};
  BooleanProperty m_normalizeCali{this, "NormalizeCali", true};
  BooleanProperty m_timeOriginShift{this, "TimeOriginShift", false};
  BooleanProperty m_subtractBaseline{this, "SubtractBaseline", true};
  BooleanArrayProperty m_injPointCorrLayer{this, "InjPointCorrLayer", {false, true, true, false}};
  BooleanArrayProperty m_injPointUseTauR{this, "InjPointUseTauR", {false, false, true, false}};
  
  LArWave exp2Tri(const LArWave &,const unsigned N, const double dt, const LArWFParams& params) const ;
  LArWave physPred(LArCaliWave &);
  static double caliPhysCorr ( double t, const LArWFParams& params) ;
  static LArWave caliPhysCorr(const unsigned N, const double dt, const LArWFParams& params) ;
  LArWave injResp (const LArWave& w,unsigned N, double dt, const LArWFParams& params) const;
  LArWave stepResp (const LArCaliWave& gCali, const LArWFParams& params) const;
  LArWave step2Tri (const LArWave& w, unsigned N, double dt, const LArWFParams& params) const;
  static double stepPhysCorr ( double t, const double dT) ;
  static LArWave stepPhysCorr(unsigned N, double dt, const double dT) ;
  static LArWave stepCorr(unsigned N, double dt, const LArWFParams& params) ;
  static double stepCorr ( double t, const LArWFParams& params) ;
  static LArWave injCorr(unsigned N, double dt, const LArWFParams& params) ;
  static double injCorr ( double t, const LArWFParams& params) ;
  

};

#endif
