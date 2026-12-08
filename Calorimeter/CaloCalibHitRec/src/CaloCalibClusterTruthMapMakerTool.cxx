/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "CaloCalibHitRec/CaloCalibClusterTruthMapMakerTool.h"


CaloCalibClusterTruthMapMakerTool::CaloCalibClusterTruthMapMakerTool(
    const std::string& type,
    const std::string& name,
    const IInterface* parent)
  : AthAlgTool(type, name, parent)
{}

StatusCode CaloCalibClusterTruthMapMakerTool::initialize(){
  ATH_MSG_DEBUG("Recording truth map with key: " << m_mapIdentifierToCalibHitsWriteHandleKey.key());
  // an empty key switches that input off
  ATH_CHECK(m_tileActiveCaloCalibrationHitReadHandleKey.initialize(SG::AllowEmpty));
  ATH_CHECK(m_tileInactiveCaloCalibrationHitReadHandleKey.initialize(SG::AllowEmpty));
  ATH_CHECK(m_tileDMCaloCalibrationHitReadHandleKey.initialize(SG::AllowEmpty));
  
  ATH_CHECK(m_lArActiveCaloCalibrationHitReadHandleKey.initialize(SG::AllowEmpty));
  ATH_CHECK(m_lArInactiveCaloCalibrationHitReadHandleKey.initialize(SG::AllowEmpty));
  ATH_CHECK(m_lArDMCaloCalibrationHitReadHandleKey.initialize(SG::AllowEmpty));

  ATH_CHECK(m_truthParticleReadHandleKey.initialize());

  ATH_CHECK(m_mapIdentifierToCalibHitsWriteHandleKey.initialize());
  

  return StatusCode::SUCCESS;

}

StatusCode CaloCalibClusterTruthMapMakerTool::execute(const EventContext& ctx, [[maybe_unused]]xAOD::CaloClusterContainer* theClusColl) const{

  SG::WriteHandle<std::map<Identifier,std::vector<const CaloCalibrationHit*> > > mapIdentifierToCalibHitsWriteHandle(m_mapIdentifierToCalibHitsWriteHandleKey,ctx);
  ATH_CHECK(mapIdentifierToCalibHitsWriteHandle.record(std::make_unique<std::map<Identifier,std::vector<const CaloCalibrationHit*> > >()));
  fillIdentifierToCaloHitMap(*mapIdentifierToCalibHitsWriteHandle, ctx);
  
  return StatusCode::SUCCESS;
}


StatusCode CaloCalibClusterTruthMapMakerTool::finalize(){return StatusCode::SUCCESS;}

void CaloCalibClusterTruthMapMakerTool::fillIdentifierToCaloHitMap(std::map<Identifier,std::vector<const CaloCalibrationHit*> >& identifierToCaloHitMap, const EventContext& ctx) const{

  //get calibration hit containers and add them to a vector

  std::vector<SG::ReadHandle<CaloCalibrationHitContainer> > calibrationHitReadHandles;

  if (!m_tileActiveCaloCalibrationHitReadHandleKey.empty()) {
    SG::ReadHandle<CaloCalibrationHitContainer> tileActiveCaloCalibrationHitReadHandle(m_tileActiveCaloCalibrationHitReadHandleKey,ctx);
    if (!tileActiveCaloCalibrationHitReadHandle.isValid()) ATH_MSG_WARNING("Could not retrieve CaloCalibrationHitContainer with key " << tileActiveCaloCalibrationHitReadHandle.key());
    else calibrationHitReadHandles.push_back(std::move(tileActiveCaloCalibrationHitReadHandle));
  }

  if (!m_tileInactiveCaloCalibrationHitReadHandleKey.empty()) {
    SG::ReadHandle<CaloCalibrationHitContainer> tileInactiveCaloCalibrationHitReadHandle(m_tileInactiveCaloCalibrationHitReadHandleKey,ctx);
    if (!tileInactiveCaloCalibrationHitReadHandle.isValid()) ATH_MSG_WARNING("Could not retrieve CaloCalibrationHitContainer with key " << tileInactiveCaloCalibrationHitReadHandle.key());
    else calibrationHitReadHandles.push_back(std::move(tileInactiveCaloCalibrationHitReadHandle));
  }

  if (!m_tileDMCaloCalibrationHitReadHandleKey.empty()) {
    SG::ReadHandle<CaloCalibrationHitContainer> tileDMCaloCalibrationHitReadHandle(m_tileDMCaloCalibrationHitReadHandleKey,ctx);
    if (!tileDMCaloCalibrationHitReadHandle.isValid()) ATH_MSG_WARNING("Could not retrieve CaloCalibrationHitContainer with key " << tileDMCaloCalibrationHitReadHandle.key());

    else calibrationHitReadHandles.push_back(std::move(tileDMCaloCalibrationHitReadHandle));
  }

  if (!m_lArActiveCaloCalibrationHitReadHandleKey.empty()) {
    SG::ReadHandle<CaloCalibrationHitContainer> lArActiveCaloCalibrationHitReadHandle(m_lArActiveCaloCalibrationHitReadHandleKey,ctx);
    if (!lArActiveCaloCalibrationHitReadHandle.isValid()) ATH_MSG_WARNING("Could not retrieve CaloCalibrationHitContainer with key " << lArActiveCaloCalibrationHitReadHandle.key());
    else calibrationHitReadHandles.push_back(std::move(lArActiveCaloCalibrationHitReadHandle));
  }

  if (!m_lArInactiveCaloCalibrationHitReadHandleKey.empty()) {
    SG::ReadHandle<CaloCalibrationHitContainer> lArInactiveCaloCalibrationHitReadHandle(m_lArInactiveCaloCalibrationHitReadHandleKey,ctx);
    if (!lArInactiveCaloCalibrationHitReadHandle.isValid()) ATH_MSG_WARNING("Could not retrieve CaloCalibrationHitContainer with key " << lArInactiveCaloCalibrationHitReadHandle.key());
    else calibrationHitReadHandles.push_back(std::move(lArInactiveCaloCalibrationHitReadHandle));
  }

  if (!m_lArDMCaloCalibrationHitReadHandleKey.empty()) {
    SG::ReadHandle<CaloCalibrationHitContainer> lArDMCaloCalibrationHitReadHandle(m_lArDMCaloCalibrationHitReadHandleKey,ctx);
    if (!lArDMCaloCalibrationHitReadHandle.isValid()) ATH_MSG_WARNING("Could not retrieve CaloCalibrationHitContainer with key " << lArDMCaloCalibrationHitReadHandle.key());
    else calibrationHitReadHandles.push_back(std::move(lArDMCaloCalibrationHitReadHandle));
  }
  
  for (auto& thisCalibrationHitReadHandle : calibrationHitReadHandles){
    for (const auto *thisCalibrationHit : *thisCalibrationHitReadHandle){

      if (!thisCalibrationHit) {
        ATH_MSG_WARNING("Got invalid pointer to CaloCalibrationHit in container with key :" << thisCalibrationHitReadHandle.key());
        continue;
      }

      //fill the map
      Identifier thisIdentifier = thisCalibrationHit->cellID();

      auto [it, inserted] =
          identifierToCaloHitMap.try_emplace(thisIdentifier);

      it->second.push_back(thisCalibrationHit);
      
    }//loop on calibration hits in a container
  }//loop over calibration hit containers
  
}
