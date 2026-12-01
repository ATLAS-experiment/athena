//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/** This algorithm produces a column-wise NTuple
    out of a LArWFParamsContainer. Only the finalize
    method is used, initalize and execute are empty.
    The key of the container is given by the jobOption 
    'ContainerKey'. 
   * @author M. Fanti
   * 27. 2. 2004


*/

#ifndef LARWFPARAMS2NTUPLE_H
#define LARWFPARAMS2NTUPLE_H

#include "LArCond2NtupleBase.h"

class LArWFParams2Ntuple : public LArCond2NtupleBase
{
 public:
  using LArCond2NtupleBase::LArCond2NtupleBase;
  ~LArWFParams2Ntuple();

  //standard algorithm methods
  StatusCode  initialize();
  StatusCode execute(const EventContext&) {return StatusCode::SUCCESS;}
  virtual StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}

 private:

  // bool m_useContainers , m_useComplete ,
  BooleanProperty m_dumpCaliPulseParams{this, "DumpCaliPulseParams", false};
  BooleanProperty m_dumpDetCellParams{this, "DumpDetCellParams", false};
  BooleanProperty m_dumpPhysCaliTdiff{this, "DumpPhysCaliTdiff", false};
  BooleanProperty m_dumpTdrift{this, "DumpTdrift", false};
  BooleanProperty m_dumpOFCBin{this, "DumpOFCBin", false};
  StringProperty m_caliPulseParamsKey{this, "CaliPulseParamsKey", "LArCaliPulseParams"};
  StringProperty m_detCellParamsKey{this, "DetCellParamsKey", "LArDetCellParams"};
  StringProperty m_physCaliTDiffKey{this, "PhysCaliTDiffKey", "LArPhysCaliTDiff"};
  StringProperty m_tdriftKey{this, "TdriftKey", "LArTdrift"};
  StringProperty m_ofcBinKey{this, "OFCBinKey", "LArOFCBin"};

};

#endif
