/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Dear emacs, this is -*-c++-*-
#ifndef LARFEBTIMEOFFSET2NTUPLE_H
#define LARFEBTIMEOFFSET2NTUPLE_H

#include "CxxUtils/checker_macros.h"
#include "LArCond2NtupleBase.h"

class LArFebTimeOffset2Ntuple: public LArCond2NtupleBase {

 public:

  using LArCond2NtupleBase::LArCond2NtupleBase;

  virtual ~LArFebTimeOffset2Ntuple();

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext&) override {return StatusCode::SUCCESS;}
  virtual StatusCode stop ATLAS_NOT_THREAD_SAFE() override; //<< Do the work here


 private:
  StringProperty m_inputContainer{this, "ContainerKey", "FebTimeOffset"};
  IntegerProperty m_gain{this, "Gain", 0};
};


#endif
