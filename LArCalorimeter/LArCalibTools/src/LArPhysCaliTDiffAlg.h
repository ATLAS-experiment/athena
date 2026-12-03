/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Dear emacs, this is -*-c++-*-
#ifndef LARPHYSTCALIDIFFALG_H
#define LARPHYSTCALIDIFFALG_H

#include "LArCond2NtupleBase.h"

class LArPhysCaliTDiffAlg: public LArCond2NtupleBase {

 public:

  using LArCond2NtupleBase::LArCond2NtupleBase;

  virtual ~LArPhysCaliTDiffAlg();

  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);// {return StatusCode::SUCCESS;}
  //  StatusCode stop(); //<< Do the work here
  StatusCode finalize() {return StatusCode::SUCCESS;}


 private:
  StringProperty m_inputContainer{this, "InputContainer", "LArPhysCaliTdiffIn"};
  StringProperty m_outputContainer{this, "OutputContainer", "LArPhysCaliTdiff"};
  StringProperty m_fileName{this, "FileName", ""};

  BooleanProperty m_perFebMG{this, "PerFebMGCorr", false};


};


#endif
