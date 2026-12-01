//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/** This algrithm produces a column-wise NTuple out of a
    LArCaliWaveContainer or a LArPhysWaveContainer 
  * @author M. Delmastro
  * 01. 06. 2004 
  * Last update:
  * - M. Delmastro: 19/4/2008, migrate to LArCond2NtupleBase,
  * added computation and storing of Wave-derived information.
  * - W. Lampl: 22/9/2008, introduce common base-class LArWaves2Ntuple
*/

#ifndef LARCALIWAVES2NTUPLE_H
#define LARCALIWAVES2NTUPLE_H

#include "CxxUtils/checker_macros.h"
#include "LArWaves2Ntuple.h"
#include "LArRawConditions/LArCaliWaveContainer.h"
#include "LArRawConditions/LArWaveHelper.h"

class LArCaliWaves2Ntuple : public  LArWaves2Ntuple
{

 public:

  using LArWaves2Ntuple::LArWaves2Ntuple;
  ~LArCaliWaves2Ntuple();

  //standard algorithm methods
  virtual StatusCode initialize() override;
  virtual StatusCode stop ATLAS_NOT_THREAD_SAFE () override;

 private:
  bool writeEntry(const HWIdentifier chid,  const unsigned gain, const LArCaliWave& wave, const LArCalibLineMapping *clCont); 
  
  StringArrayProperty m_keylist{this, "KeyList", {}}; 
  StringProperty m_ntName{this, "NtupleName", "DELAYS"};
  StringProperty m_ntFile{this, "NtupleFile", "FILE1"};   
  BooleanProperty m_dacSaturSkip{this, "DACSaturSkip", false};
  BooleanProperty m_saveJitter{this, "SaveJitter", false};
  BooleanProperty m_addCorrUndo{this, "AddCorrUndo", true};
  BooleanProperty m_applyCorr{this, "ApplyCorrection", false};

  UnsignedIntegerArrayProperty m_dacSaturLayer0{this, "DACSaturPS", {}};
  UnsignedIntegerArrayProperty m_dacSaturLayer1{this, "DACSaturStrips", {}};
  UnsignedIntegerArrayProperty m_dacSaturLayer2{this, "DACSaturMiddle", {}};
  UnsignedIntegerArrayProperty m_dacSaturLayer3{this, "DACSaturBack", {}};

   // Book specialized leaves 
  NTuple::Item<long>    m_dac;
  NTuple::Item<long>    m_gain;
  NTuple::Item<long>    m_nPulsedCalibLines;
  NTuple::Item<long>    m_isPulsed;
  NTuple::Array<int>   m_pulsedCalibLines;
  NTuple::Item<double>  m_jitter;
  NTuple::Item<long>    m_corrUndo;

};

#endif
