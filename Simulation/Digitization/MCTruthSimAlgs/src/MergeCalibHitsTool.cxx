/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "MergeCalibHitsTool.h"

#include "CaloSimEvent/CaloCalibrationHit.h"
#include "CaloSimEvent/CaloCalibrationHitContainer.h"
#include "GeneratorObjects/McEventCollection.h"

#include <array>

MergeCalibHitsTool::MergeCalibHitsTool(const std::string& type,
                                       const std::string& name,
                                       const IInterface* parent) :
  PileUpToolBase(type, name, parent)
{
}

StatusCode MergeCalibHitsTool::initialize() {
  ATH_MSG_VERBOSE ( "initialize()" );

  ATH_CHECK(m_pMergeSvc.retrieve());

  // list of CaloCalibrationHit containers
  if(m_oldFormat) {
    m_CalibrationHitContainer.reserve(5);
    m_CalibrationHitContainer.push_back("LArCalibrationHitActive");
    m_CalibrationHitContainer.push_back("LArCalibrationHitDeadMaterial");
    m_CalibrationHitContainer.push_back("LArCalibrationHitInactive");
    m_CalibrationHitContainer.push_back("TileCalibrationCellHitCnt");
    m_CalibrationHitContainer.push_back("TileCalibrationDMHitCnt");
  }
  else {
    m_CalibrationHitContainer.reserve(6);
    m_CalibrationHitContainer.push_back("LArCalibrationHitActive");
    m_CalibrationHitContainer.push_back("LArCalibrationHitDeadMaterial");
    m_CalibrationHitContainer.push_back("LArCalibrationHitInactive");
    m_CalibrationHitContainer.push_back("TileCalibHitActiveCell");
    m_CalibrationHitContainer.push_back("TileCalibHitInactiveCell");
    m_CalibrationHitContainer.push_back("TileCalibHitDeadMaterial");
  }
  m_isDeadMaterial.clear();
  m_puThreshold.clear();
  for (const std::string& name : m_CalibrationHitContainer) {
    m_isDeadMaterial.push_back(name.find("DeadMaterial") != std::string::npos ||
                               name == "TileCalibrationDMHitCnt");
    const bool isInactive = name.find("Inactive") != std::string::npos;
    m_puThreshold.push_back(isInactive ? m_puInactiveThreshold.value() : m_puActiveThreshold.value());
  }
  if (m_keepPileUp) {
    ATH_MSG_INFO("Keeping in-time pile-up calibration hits in <name>_PU containers, PileUpIdStride "
                 << m_pileUpIdStride.value() << ", energy thresholds: active " << m_puActiveThreshold.value()
                 << " MeV, inactive " << m_puInactiveThreshold.value() << " MeV");
  }
  return StatusCode::SUCCESS;
}


StatusCode MergeCalibHitsTool::prepareEvent(const EventContext& /*ctx*/,unsigned int nInputEvents) {
  ATH_MSG_VERBOSE ( "Calling prepareEvent()" );
  ATH_MSG_VERBOSE( "prepareEvent: there are " << nInputEvents << " subevents in this event.");
  m_firstSubEvent = true;
  m_nPileUpSeen = 0;
  m_nBadPileUpIds = 0;
  //clean up pointers from the last event
  m_outputContainers.clear();
  m_outputContainers.resize(m_CalibrationHitContainer.size());
  m_outputContainersPU.clear();
  m_outputContainersPU.resize(m_CalibrationHitContainer.size());
  return StatusCode::SUCCESS;
}

StatusCode MergeCalibHitsTool::processBunchXing(int bunchXing,
                                                SubEventIterator bSubEvents,
                                                SubEventIterator eSubEvents)
{
  for (SubEventIterator iEvt = bSubEvents; iEvt != eSubEvents; ++iEvt) {
    const bool isSignal = (iEvt->type() == xAOD::EventInfo_v1::PileUpType::Signal);
    const bool isInTimePileUp = !isSignal && m_keepPileUp && bunchXing == 0;
    // the signal is copied once; pile-up only if requested and in time
    if (isSignal ? !m_firstSubEvent : !isInTimePileUp) continue;
    if (isSignal) {
      ATH_MSG_DEBUG ( " Found the Signal event! " );
    }

    // k counts all in-time pile-up collisions, so that it matches the GenEvent position
    // in the merged McEventCollection (signal = 0)
    const unsigned int k = isSignal ? 0 : ++m_nPileUpSeen;
    const HepMC::GenEvent* genEvt = nullptr;
    if (!isSignal) {
      const McEventCollection* truth = nullptr;
      if (m_pMergeSvc->retrieveSingleSubEvtData(m_truthCollInputKey.value(), truth, bunchXing, iEvt).isSuccess() &&
          truth && !truth->empty()) {
        genEvt = truth->front();
      }
    }
    std::vector<std::unique_ptr<CaloCalibrationHitContainer>>& outputs =
      isSignal ? m_outputContainers : m_outputContainersPU;

    // loop over containers
    for (std::size_t iHitContainer = 0; iHitContainer < m_CalibrationHitContainer.size(); ++iHitContainer) {
      // no dead-material hits for pile-up
      if (!isSignal && m_isDeadMaterial[iHitContainer]) continue;
      const std::string& name = m_CalibrationHitContainer[iHitContainer];
      ATH_MSG_VERBOSE ( " Bunch Crossing: " << bunchXing << ". Process CalibrationHit container " << name );
      const CaloCalibrationHitContainer* hitCont = nullptr;
      if (!m_pMergeSvc->retrieveSingleSubEvtData(name, hitCont, bunchXing, iEvt).isSuccess()) {
        ATH_MSG_VERBOSE("CaloCalibrationHitContainer not found for event key " << name);
        continue;
      }

      if (!outputs[iHitContainer]) {
        outputs[iHitContainer] = std::make_unique<CaloCalibrationHitContainer>(isSignal ? name : name + "_PU");
      }
      // loop over this container, perform a deep brute-force copy
      for (const CaloCalibrationHit* hit : *hitCont) {
        if (isSignal) {
          outputs[iHitContainer]->push_back(std::make_unique<CaloCalibrationHit>(*hit));
          continue;
        }
        // skip low-energy pile-up hits
        if (hit->energyEM() + hit->energyNonEM() < m_puThreshold[iHitContainer]) continue;
        const int id = encodePileUpId(hit->particleID(), k, genEvt);
        // set the unique ID too, so that no truth link is created per hit
        outputs[iHitContainer]->push_back(std::make_unique<CaloCalibrationHit>(
          hit->cellID(), hit->energyEM(), hit->energyNonEM(), hit->energyInvisible(), hit->energyEscaped(), id, id));
      }
      ATH_MSG_DEBUG ( " Number of hits found in this " << name << (isSignal ? "" : "_PU")
                      << " container = " << hitCont->size() );
    }
    if (isSignal) m_firstSubEvent = false;
  }

  return StatusCode::SUCCESS;
}

int MergeCalibHitsTool::encodePileUpId(int barcode, unsigned int k, const HepMC::GenEvent* genEvt) {
  if (barcode <= HepMC::UNDEFINED_ID) return barcode;
  const HepMC::ConstGenParticlePtr particle = genEvt ? HepMC::barcode_to_particle(genEvt, barcode) : nullptr;
  const int uniqueID = particle ? HepMC::uniqueID(particle) : HepMC::UNDEFINED_ID;
  if (uniqueID <= HepMC::UNDEFINED_ID || static_cast<unsigned int>(uniqueID) >= m_pileUpIdStride) {
    ++m_nBadPileUpIds;
    return HepMC::UNDEFINED_ID;
  }
  return uniqueID + static_cast<int>(k * m_pileUpIdStride);
}

StatusCode MergeCalibHitsTool::mergeEvent(const EventContext& /*ctx*/) {
  for (std::size_t iHitContainer = 0; iHitContainer < m_CalibrationHitContainer.size(); ++iHitContainer) {
    const std::string& name = m_CalibrationHitContainer[iHitContainer];
    // the persistent format cannot store larger containers
    const std::array<const CaloCalibrationHitContainer*, 2> toRecord{m_outputContainers[iHitContainer].get(),
                                                                     m_outputContainersPU[iHitContainer].get()};
    for (const CaloCalibrationHitContainer* cont : toRecord) {
      if (cont && cont->size() > s_maxHitsPerContainer) {
        ATH_MSG_ERROR ( cont->Name() << " has " << cont->size() << " hits, more than the "
                        << s_maxHitsPerContainer << " the persistent format can store"
                        << " (raise PileUp*HitEnergyThreshold)" );
        return StatusCode::FAILURE;
      }
    }
    //don't bother recording unused containers!
    if (m_outputContainers[iHitContainer] &&
        !evtStore()->record(std::move(m_outputContainers[iHitContainer]), name).isSuccess()) {
      ATH_MSG_ERROR ( " Cannot record new calibration hit in overlayed event " );
      return StatusCode::FAILURE;
    }
    if (m_outputContainersPU[iHitContainer] &&
        !evtStore()->record(std::move(m_outputContainersPU[iHitContainer]), name + "_PU").isSuccess()) {
      ATH_MSG_ERROR ( " Cannot record pile-up calibration hits " << name << "_PU in overlayed event " );
      return StatusCode::FAILURE;
    }
  }   // end of loop over the various types of calo calibration hits
  if (m_nBadPileUpIds > 0) {
    ATH_MSG_WARNING ( m_nBadPileUpIds << " pile-up calibration hits have no particle with a unique ID below PileUpIdStride ("
                      << m_pileUpIdStride.value() << "); they are stored without a particle" );
  }
  ATH_MSG_DEBUG ( " In-time pile-up collisions seen: " << m_nPileUpSeen );
  return StatusCode::SUCCESS;
}

StatusCode MergeCalibHitsTool::processAllSubEvents(const EventContext& /*ctx*/) {
  ATH_MSG_VERBOSE ( "processAllSubEvents()" );

  // loop over containers
  for (unsigned int iHitContainer=0;iHitContainer<m_CalibrationHitContainer.size();iHitContainer++) {

    ATH_MSG_DEBUG ( " Process CalibrationHit container " << m_CalibrationHitContainer[iHitContainer] );

    const CaloCalibrationHitContainer* hitCont;

    // if container not there from pileupservice, do nothing
    if (!(m_pMergeSvc->retrieveOriginal(m_CalibrationHitContainer[iHitContainer]
                                        ,hitCont).isSuccess())  ||  !hitCont) {
      ATH_MSG_DEBUG ( " Cannot find calibrationHit from PileUp service " );
      continue;
    }

    // create new container for overlayed event
    CaloCalibrationHitContainer* newContainer = new CaloCalibrationHitContainer(m_CalibrationHitContainer[iHitContainer]);

    // loop over this container, perform a deep brute-force copy
    int nhit=0;
    ATH_MSG_DEBUG ( " Start loop over calibration hits of signal event " );
    for (const CaloCalibrationHit* hit : *hitCont) {
      nhit++;
      newContainer->push_back(new CaloCalibrationHit(*hit));
    }   // end of loop over calibration hits

    ATH_MSG_DEBUG ( " Number of hits found in this container " << nhit );

    // record new container in overlayed event
    if (!(evtStore()->record(newContainer,m_CalibrationHitContainer[iHitContainer]).isSuccess())) {
      ATH_MSG_ERROR ( " Cannot record new calibration hit in overlayed event " );
      return StatusCode::FAILURE;
    }

  }   // end of loop over the various types of calo calibration hits

  return StatusCode::SUCCESS;
}
