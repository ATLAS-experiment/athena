//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/** This algrithm produces a column-wise NTuple
    out of a LArRawRampContainer. Only the finalize
    method is used, initalize and execute are empty.
    The key of the container is given by the jobOption 
    'ContainerKey'. 
   * @author W. Lampl
   * 25. 2. 2004
   * Modifications:
   * - S. Laplace: 10/04: added a few fields (max sample, etc...)
   * - S. Laplace: 03/05: added individual samples (on demand, driven by jobOption)
*/

#ifndef LARRAMPS2NTUPLE_H
#define LARRAMPS2NTUPLE_H
#include "LArCond2NtupleBase.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "LArElecCalib/ILArRamp.h"

#include "CxxUtils/checker_macros.h"

class ATLAS_NOT_THREAD_SAFE LArRamps2Ntuple : public LArCond2NtupleBase 
{
 public:
  using LArCond2NtupleBase::LArCond2NtupleBase;
  ~LArRamps2Ntuple();

  //standard algorithm methods
  StatusCode initialize();
  virtual StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}

 private:
  BooleanProperty m_rawRamp{this, "RawRamp", false};
  BooleanProperty m_saveAllSamples{this, "SaveAllSamples", false};
  BooleanProperty m_applyCorr{this, "ApplyCorr", false};
  BooleanProperty m_addCorrUndo{this, "AddCorrUndo", true};
  StringArrayProperty m_contKey{this, "ContainerKey", {}, "List of keys of RawRamp containers"};
  SG::ReadCondHandleKey<ILArRamp> m_rampKey{this, "RampKey", "LArRamp", "Key of LArRampComplete or LArRampMC objects"};
  StringProperty m_ntName{this, "NtupleName", "RAMPS"};

};

#endif
