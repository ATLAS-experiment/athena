/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "LArFebTimeOffset2Ntuple.h"
#include "LArRawConditions/LArFEBTimeOffset.h"

#include "LArIdentifier/LArOnlineID.h"

LArFebTimeOffset2Ntuple::~LArFebTimeOffset2Ntuple() = default;


StatusCode LArFebTimeOffset2Ntuple::initialize() {
  m_ntTitle="FebTimeOffsets";
  m_ntpath="/NTUPLES/FILE1/FEBTIME";

  //m_ntTitle="TimeDiffs";
  //m_ntpath=std::string("/NTUPLES/FILE1/TIMEDIFF");
  return LArCond2NtupleBase::initialize();
}

StatusCode LArFebTimeOffset2Ntuple::stop ATLAS_NOT_THREAD_SAFE () {

  //std::cout << detStore()->dump() << std::endl;
  NTuple::Item<float> offset;
  NTuple::Item<long> gain;


  m_nt->addItem("gain",gain,0,3).ignore();
  m_nt->addItem("offset",offset,-5000,5000).ignore();

  const LArFEBTimeOffset* feboffsets;
  //if (detStore()->retrieve(feboffsets,m_inputContainer).isFailure()) {
  if (detStore()->retrieve(feboffsets).isFailure()) {
    ATH_MSG_ERROR( "Failed to retrieve LArFEBTimeOffset with key " << m_inputContainer.value() );
    return StatusCode::FAILURE;
  }
  
  const float novalue=-99999;
  (const_cast<LArFEBTimeOffset*>(feboffsets))->setDefaultReturnValue(novalue);


  for (const HWIdentifier fid: m_onlineId->feb_range()) {
    offset=feboffsets->TimeOffset(fid);
    
    //FIXME: The PhysWave shifter fills 0 for all not-present FEBs.
    if (offset!=0 && offset!=novalue) {
      gain=m_gain;
      fillFromIdentifier(fid);

      StatusCode sc=ntupleSvc()->writeRecord(m_nt);
      if (sc!=StatusCode::SUCCESS) {
	ATH_MSG_ERROR( "writeRecord failed" );
	return StatusCode::FAILURE;
      }
    }//end if have value
  } // end loop over feb identifiers
  
  return StatusCode::SUCCESS;
}
