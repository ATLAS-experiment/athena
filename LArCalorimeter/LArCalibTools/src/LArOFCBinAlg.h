/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Dear emacs, this is -*-c++-*-
#ifndef LAROFCBINALG_H
#define LAROFCBINALG_H

#include "LArCond2NtupleBase.h"
#include "LArCabling/LArOnOffIdMapping.h"

class LArOFCBinAlg: public LArCond2NtupleBase {

 public:

  using LArCond2NtupleBase::LArCond2NtupleBase;

  virtual ~LArOFCBinAlg();

  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);// {return StatusCode::SUCCESS;}
  //  StatusCode stop(); //<< Do the work here
  StatusCode finalize() {return StatusCode::SUCCESS;}


 private:
  StringProperty m_inputContainer{this, "InputContainer", "LArOFCBinIn"};
  StringProperty m_outputContainer{this, "OutputContainer", "LArOFCBin"};
  StringProperty m_fileName{this, "FileName", ""};

  BooleanProperty m_perFebMG{this, "PerFebMGCorr", true};
  BooleanProperty m_perFeb{this, "PerFebCorr", false};


};


#endif
