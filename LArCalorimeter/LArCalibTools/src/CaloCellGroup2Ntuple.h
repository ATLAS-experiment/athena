/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef CaloCellGroup2Ntuple_H
#define CaloCellGroup2Ntuple_H

#include "LArCond2NtupleBase.h"
#include "CaloIdentifier/CaloCellGroup.h"

class CaloCellGroupList;

class CaloCellGroup2Ntuple : public LArCond2NtupleBase
{
 public:
  using LArCond2NtupleBase::LArCond2NtupleBase;
  ~CaloCellGroup2Ntuple();

  //standard algorithm methods
  virtual StatusCode initialize();
  StatusCode finalize(){return StatusCode::SUCCESS;}
  StatusCode stop();

 private:
  StringArrayProperty m_groupInit{this, "group", {}};
  CaloCellGroupList m_cellGroupList;
};

#endif
