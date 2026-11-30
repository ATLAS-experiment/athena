//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef LARDELTARESPTOOL_H
#define LARDELTARESPTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"

#include "LArRawConditions/LArWFParams.h"
#include "LArRawConditions/LArCaliWave.h"
#include "LArRawConditions/LArWaveHelper.h"

static const InterfaceID IID_LArDeltaRespTool("LArDeltaRespTool", 1 , 0); 

class LArDeltaRespTool : public AthAlgTool
{
 public: 

  // Retrieve interface ID
  static const InterfaceID& interfaceID() { return IID_LArDeltaRespTool; }

  // constructor
   using AthAlgTool::AthAlgTool;

  // destructor 
  virtual ~LArDeltaRespTool(); 

  virtual StatusCode initialize(){return StatusCode::SUCCESS;}
  virtual StatusCode finalize(){return StatusCode::SUCCESS;}

  LArCaliWave makeLArDeltaResp(const LArWFParams &, const LArCaliWave &);

 private:
  
  static const int DEFAULT;
  
  LArCaliWave m_gCali;
  LArCaliWave m_gDelta;
  
  BooleanProperty m_injPointCorr{this, "InjPointCorr", true};
  BooleanProperty m_normalizeCali{this, "NormalizeCali", true};
  BooleanProperty m_timeOriginShift{this, "TimeOriginShift", false};
  BooleanProperty m_subtractBaseline{this, "SubtractBaseline", true};
  
  double m_Tdrift{0};
  double m_Fstep{0};
  double m_Tcal{0};
  double m_Omega0{0};
  double m_Taur{0};
  unsigned m_Tstart{0};

  void compute_deltaresp();

  LArWave deltaResp( const LArWave & ) const ;  
  LArWave deltaCorr() const;
  double  deltaCorr( double t ) const;

  LArWave injResp (const LArWave& w) const;
  LArWave injCorr() const;
  double injCorr ( double t ) const;

};

#endif
