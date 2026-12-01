/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef CaloCondBlob2Ntuple_H
#define CaloCondBlob2Ntuple_H

#include "LArCond2NtupleBase.h"

class CaloCondBlob2Ntuple : public LArCond2NtupleBase
{
 public:
  using LArCond2NtupleBase::LArCond2NtupleBase;
  ~CaloCondBlob2Ntuple();

  //standard algorithm methods
  virtual StatusCode initialize();
  StatusCode finalize(){return StatusCode::SUCCESS;}
  StatusCode stop();

 private:
  StringProperty m_folder{this, "Folder", ""};
};

#endif
