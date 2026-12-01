//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/** This algrithm produces a column-wise NTuple out of a
    LArPhysWaveContainer 
  * @author M. Delmastro
  * 01. 06. 2004 
  * Last update:
  * - M. Delmastro: 19/4/2008, migrate to LArCond2NtupleBase,
  * added computation and storing of Wave-derived information.
  * - W. Lampl: 22/9/2008, introduce common base-class LArWaves2Ntuple
  */

#ifndef LARPHYSWAVES2NTUPLE_H
#define LARPHYSWAVES2NTUPLE_H
#include "LArWaves2Ntuple.h"

#include "LArRawConditions/LArPhysWaveContainer.h"

#include "LArRawConditions/LArWaveHelper.h"

class LArPhysWaves2Ntuple : public  LArWaves2Ntuple
{

 public:

  using LArWaves2Ntuple::LArWaves2Ntuple;
  ~LArPhysWaves2Ntuple();

  //standard algorithm methods
  StatusCode initialize();
  virtual StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}

 private:
  bool writeEntry(const HWIdentifier chid,  const unsigned gain, const LArPhysWave& wave); 
  
  StringArrayProperty m_keylist{this, "KeyList", {}}; 
  StringProperty m_ntName{this, "NtupleName", ""};
  BooleanProperty m_addCorrUndo{this, "AddCorrUndo", true};
  BooleanProperty m_applyCorr{this, "ApplyCorrection", false};

  NTuple::Item<long>    m_dac;
  NTuple::Item<long>    m_gain;
  NTuple::Item<long>    m_corrUndo;
  NTuple::Item<float>  m_timeOffset;
};

#endif
