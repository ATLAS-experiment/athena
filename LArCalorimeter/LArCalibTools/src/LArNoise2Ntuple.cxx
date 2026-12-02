/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "LArCalibTools/LArNoise2Ntuple.h"
#include "CaloIdentifier/CaloGain.h"


LArNoise2Ntuple::LArNoise2Ntuple(const std::string& name, ISvcLocator* pSvcLocator): 
  LArCond2NtupleBase(name, pSvcLocator) { 
  m_ntTitle="Noise";
}

LArNoise2Ntuple::~LArNoise2Ntuple() 
= default;

StatusCode LArNoise2Ntuple::initialize() {

  m_ntpath=std::string("/NTUPLES/FILE1/")+m_ntName.value();
  ATH_CHECK(m_contKey.initialize());
  return LArCond2NtupleBase::initialize();
}

StatusCode LArNoise2Ntuple::stop() {
  const EventContext& ctx = Gaudi::Hive::currentContext();

  SG::ReadCondHandle<ILArNoise> noiseHdl{m_contKey, ctx};
  const ILArNoise* larNoise(*noiseHdl);
  if (!larNoise) {
     ATH_MSG_ERROR( "Unable to retrieve ILArNoise with key " 
               << m_contKey.key() << " from CondStore" );
     return StatusCode::FAILURE;
  }

 const LArOnOffIdMapping *cabling=nullptr;
 SG::ReadCondHandle<LArOnOffIdMapping> cablingHdl{m_cablingKey, ctx};
 cabling=*cablingHdl;

 if(!cabling) {
    ATH_MSG_WARNING( "Do not have cabling object LArOnOffIdMapping" );
    return StatusCode::FAILURE;
 }

 NTuple::Item<long> cellIndex,gain;
 NTuple::Item<float> noise;
 StatusCode sc;

 sc=m_nt->addItem("icell",cellIndex,0,200000);
 if (sc!=StatusCode::SUCCESS)
   {ATH_MSG_ERROR( "addItem 'Cell Index' failed" );
    return StatusCode::FAILURE;
   }

 sc=m_nt->addItem("gain",gain,0,3);
 if (sc!=StatusCode::SUCCESS)
   {ATH_MSG_ERROR( "addItem 'gain' failed" );
    return StatusCode::FAILURE;
   }


 sc=m_nt->addItem("noise",noise);
 if (sc!=StatusCode::SUCCESS)
   {ATH_MSG_ERROR( "addItem 'noise' failed" );
    return StatusCode::FAILURE;
   }

 unsigned cellCounter=0;
 long maxgain= m_isSC ? CaloGain::LARMEDIUMGAIN : CaloGain::LARNGAIN;
 for(long igain=CaloGain::LARHIGHGAIN; igain<maxgain; igain++) {
  for (const HWIdentifier hwid: m_onlineId->channel_range()) {
     if ( cabling->isOnlineConnected(hwid)) {
	 fillFromIdentifier(hwid);       
	 cellIndex = cellCounter;
         gain=igain;     
	 noise = larNoise->noise(hwid,igain);
	 sc=ntupleSvc()->writeRecord(m_nt);
	 if (sc!=StatusCode::SUCCESS) {
	   ATH_MSG_ERROR( "writeRecord failed" );
	   return StatusCode::FAILURE;
	 }
     }//end if isConnected
     cellCounter++;
  }//end loop over online ID
 } // ovr gains

 ATH_MSG_INFO( "LArNoise2Ntuple has finished, " << cellCounter << " cells written");
 return StatusCode::SUCCESS;
}// end finalize-method.
   
