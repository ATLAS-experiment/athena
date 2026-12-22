/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "CTPSimulationPhase2.h"
#include "CTPTriggerThreshold.h"
#include "CTPTriggerItem.h"

#include "xAODTrigger/CTPResult.h"
#include "xAODTrigger/CTPResultAuxInfo.h"
#include "xAODTrigger/GlobalCTP.h"
#include "xAODTrigger/GlobalCTPAuxInfo.h"

#include "L1CTCommon/CTP_Constants.h"
#include "L1CTCommon/CTP_Dataformat.h"

#include "AthenaKernel/RNGWrapper.h"
#include "AthenaMonitoringKernel/Monitored.h"
#include "CxxUtils/checker_macros.h"

#include "CLHEP/Random/RandomEngine.h"

#include <iomanip>
#include <algorithm>
#include <cmath>
#include <set>

using namespace TrigConf;

LVL1CTP::CTPSimulationPhase2::CTPSimulationPhase2( const std::string& name, ISvcLocator* pSvcLocator ) :
   AthReentrantAlgorithm ( name, pSvcLocator )
{}

StatusCode
LVL1CTP::CTPSimulationPhase2::initialize() {

   ATH_MSG_DEBUG("initialize");
   if (m_forceBunchGroupPattern) {
      ATH_MSG_INFO("Will use bunchgroup pattern 0x" << std::hex << m_bunchGroupPattern);
   } else {
      ATH_MSG_INFO("Will use bunchgroup definition from bunchgroup set");
      const size_t nFromSet = TrigConf::L1BunchGroupSet{}.maxNBunchGroups();
      if (nFromSet < LVL1::CTPConstants::NUM_BUNCHGROUPS) {
         ATH_MSG_WARNING("The bunchgroup set provides only BGRP0-" << std::dec << nFromSet - 1
                         << "; BGRP" << nFromSet << "-" << LVL1::CTPConstants::NUM_BUNCHGROUPS - 1 << " are always 0");
      }
   }

   if (m_isData) {
      ATH_CHECK( m_oKeyCTPResult.assign(LVL1CTP::DEFAULT_CTPResultOutputLocation_Rerun) );
   }
   ATH_CHECK( m_bgKey.initialize( !m_forceBunchGroupPattern ) );
   ATH_CHECK( m_l1PrescalesKey.initialize( m_applyPrescales ) );

   if (m_oKeyCTPResult.empty()) {
      ATH_MSG_ERROR("CTPResultOutput key is empty — no output will be produced");
      return StatusCode::FAILURE;
   }

   // optional inputs
   ATH_CHECK( m_iKeyGlobalCTP.initialize( !m_iKeyGlobalCTP.empty() ) );
   /// TODO: Add MUCTPI input here
   /// TODO: Add LEMO input here

   if (m_iKeyGlobalCTP.empty()) {
      ATH_MSG_WARNING("All input keys are empty — only internal triggers (BGRP, RNDM) will fire");
   }

   // obligatory output
   ATH_CHECK( m_oKeyCTPResult.initialize() );

   ATH_CHECK( m_resultBuilder.retrieve() );
   ATH_CHECK( m_rngSvc.retrieve() );

   if (!m_monTool.empty()) ATH_CHECK( m_monTool.retrieve() );

   return StatusCode::SUCCESS;
}

StatusCode
LVL1CTP::CTPSimulationPhase2::start() {

   // the L1 menu comes from LVL1ConfigSvc; test jobs point it at the test menu JSON
   ATH_CHECK( detStore()->retrieve(m_l1menu) );

   // thresholds no configured input provides always have multiplicity 0; list them once
   std::set<std::string> providedThresholds;
   if (!m_iKeyGlobalCTP.empty()) {
      const std::string prefix = xAOD::GlobalCTP{}.connectorPrefix();
      for (const std::string& connName : m_l1menu->connectorNames()) {
         if (!connName.starts_with(prefix)) continue;
         for (const auto& tl : m_l1menu->connector(connName).triggerLines()) providedThresholds.insert(tl.name());
      }
   }
   m_zeroThrMultiMap.clear();
   std::string noInput;
   for (const auto& thr : m_l1menu->thresholds()) {
      m_zeroThrMultiMap[thr->name()] = 0;
      if (thr->type() != "internal" && !providedThresholds.contains(thr->name())) {
         noInput += (noInput.empty() ? "" : ", ") + thr->name();
      }
   }
   if (!noInput.empty()) {
      ATH_MSG_WARNING("No configured input provides these thresholds, so they always have multiplicity 0: " << noInput);
   }

   // configure result builder (build maps of thresholds and items based on menu)
   ATH_CHECK( m_resultBuilder->setConfiguration( *m_l1menu ) );

   return StatusCode::SUCCESS;
}

StatusCode
LVL1CTP::CTPSimulationPhase2::execute( const EventContext& context ) const {

   ATH_MSG_DEBUG("execute");

   std::map<std::string, unsigned int> thrMultiMap;
   ATH_CHECK( extractMultiplicities(thrMultiMap, context) );
   if (!m_monTool.empty()) fillInputHistograms(thrMultiMap, context);

   std::vector<uint32_t> tbp, tap, tav;
   ATH_CHECK( simulateItems(thrMultiMap, tbp, tap, tav, context) );
   if (!m_monTool.empty()) {
      fillOutputHistogram("tbp", tbp);
      fillOutputHistogram("tap", tap);
      fillOutputHistogram("tav", tav);
   }

   return StatusCode::SUCCESS;
}


template<typename T>
StatusCode
LVL1CTP::CTPSimulationPhase2::extractMultiplicitiesFromObject(
   const T& obj,
   const TrigConf::L1Menu& l1menu,
   std::map<std::string, unsigned int>& thrMultiMap) const
{

   /*
   iteratively called by extractMultiplicities() for each input type (currently GlobalCTP)
   extracts multiplicities from the input object and fills them into the thrMultiMap with keys given by the threshold names in the menu
   */

   const std::string prefix = obj.connectorPrefix();
   // loop over all connectors in the menu that match the prefix of the input object type (e.g. "GlobalOptx")
   for (const std::string& connName : l1menu.connectorNames()) {
      // if connector name doesn't start with the expected prefix for this input type, skip it
      if (!connName.starts_with(prefix)) continue;
      const auto& conn = l1menu.connector(connName);
      // loop over all trigger lines connected to this connector and extract multiplicities from the input object
      for (const auto& tl : conn.triggerLines()) {
         unsigned int multiplicity = obj.getMultiplicity(connName, tl.startbit(), tl.nbits());
         // fill multiplicity into map with key given by the threshold name in the menu; this will be used later to evaluate item logic and build CTPResult
         thrMultiMap[tl.name()] = multiplicity;
         ATH_MSG_DEBUG(tl.name() << " MULT " << multiplicity);
      }
   }
   return StatusCode::SUCCESS;
}


StatusCode
LVL1CTP::CTPSimulationPhase2::extractMultiplicities(std::map<std::string, unsigned int>& thrMultiMap,
                                                    const EventContext& context) const {

   // start with every menu threshold at 0, so the item logic can evaluate thresholds with no input
   thrMultiMap = m_zeroThrMultiMap;

   if (!m_iKeyGlobalCTP.empty()) {
      auto handle = SG::makeHandle(m_iKeyGlobalCTP, context);
      ATH_CHECK( handle.isValid() );
      ATH_CHECK( extractMultiplicitiesFromObject(*handle, *m_l1menu, thrMultiMap) );
   }
   /// TODO: Add MUCTPI input here
   /// TODO: Add LEMO input here

   ATH_CHECK( addInternalTriggerMultiplicities(thrMultiMap, context) );
   return StatusCode::SUCCESS;
}

StatusCode
LVL1CTP::CTPSimulationPhase2::addInternalTriggerMultiplicities(
   std::map<std::string, unsigned int>& thrMultiMap,
   const EventContext& context) const
{
   auto bcid = context.eventID().bunch_crossing_id();
   if (m_forceBunchGroupPattern) {
      for (size_t bg = 0; bg < LVL1::CTPConstants::NUM_BUNCHGROUPS; ++bg) {
         thrMultiMap[std::string("BGRP") + std::to_string(bg)] =
            (m_bunchGroupPattern & (0x1u << bg)) ? 1u : 0u;
      }
   } else {
      SG::ReadCondHandle<TrigConf::L1BunchGroupSet> l1bgs(m_bgKey, context);
      ATH_CHECK(l1bgs.isValid());
      for (size_t i = 0; i < l1bgs->maxNBunchGroups(); ++i) {
         thrMultiMap[std::string("BGRP") + std::to_string(i)] = l1bgs->getBunchGroup(i)->contains(bcid) ? 1u : 0u;
      }
   }
   for (size_t rndmIdx = 0; rndmIdx < LVL1::CTPConstants::NUM_RNDM_TRIGGERS; ++rndmIdx) {
      thrMultiMap[std::string("RNDM") + std::to_string(rndmIdx)] = 1u; // RNDM triggers always fire
   }

   return StatusCode::SUCCESS;
}


StatusCode
LVL1CTP::CTPSimulationPhase2::simulateItems(const std::map<std::string, unsigned int>& thrMultiMap,
                                            std::vector<uint32_t>& tbp,
                                            std::vector<uint32_t>& tap,
                                            std::vector<uint32_t>& tav,
                                            const EventContext& context) const {

   std::vector<uint32_t> tip;
   ATH_CHECK( m_resultBuilder->constructTIPVector( thrMultiMap, tip ) );

   std::map<std::string, unsigned int> itemDecisionMap;
   ATHRNG::RNGWrapper* rngWrapper = m_rngSvc->getEngine(this);
   rngWrapper->setSeed( name(), context ); // makes things reproducible per event
   CLHEP::HepRandomEngine* rndmEngine = rngWrapper->getEngine( context );
   if (m_applyPrescales) {
      SG::ReadCondHandle<TrigConf::L1PrescalesSet> l1ps(m_l1PrescalesKey, context);
      ATH_CHECK(l1ps.isValid());
      ATH_CHECK( m_resultBuilder->buildItemDecision(thrMultiMap, itemDecisionMap, rndmEngine, *l1ps) );
   } else {
      ATH_CHECK( m_resultBuilder->buildItemDecision(thrMultiMap, itemDecisionMap, rndmEngine, nullptr) );
   }

   uint16_t triggerType(0);
   ATH_CHECK( m_resultBuilder->constructResultVectors( itemDecisionMap, tbp, tap, tav, triggerType ) );

   // fill the xAOD::CTPResult object and record it in StoreGate
   auto result = std::make_unique<xAOD::CTPResult>();
   auto resultAux = std::make_unique<xAOD::CTPResultAuxInfo>();
   result->setStore( resultAux.get() );

   const std::string err = result->initialize( tip, tbp, tap, tav, triggerType,
                                               context.eventID().bunch_crossing_id(),
                                               context.eventID().time_stamp(),
                                               context.eventID().time_stamp_ns_offset(),
                                               context.eventID().lumi_block() );
   if ( !err.empty() ) {
      ATH_MSG_ERROR( "Failed to initialise xAOD::CTPResult: " << err );
      return StatusCode::FAILURE;
   }
   ATH_MSG_DEBUG( result->dumpPhase2() );

   auto ctpResultWriteHandle = SG::makeHandle( m_oKeyCTPResult, context );
   ATH_CHECK( ctpResultWriteHandle.record( std::move(result), std::move(resultAux) ) );

   return StatusCode::SUCCESS;
}


void
LVL1CTP::CTPSimulationPhase2::fillInputHistograms(const std::map<std::string, unsigned int>& thrMultiMap,
                                                  const EventContext& context) const {
                                    
   // Make histogram of events per BCID
   auto bcid = Monitored::Scalar<unsigned int>("bcid", context.eventID().bunch_crossing_id()); // Scalar links number to label

   // Separate keys and values of the map into two vectors for histogramming
   // (Monitored::Collection needs index access, which std::map lacks)
   std::vector<std::string> names;
   std::vector<unsigned int> mults;
   for (const auto& [thrName, mult] : thrMultiMap) {
      names.push_back(thrName);
      mults.push_back(mult);
   }
   // Make histogram of multiplicities per threshold name
   auto mName = Monitored::Collection("thrName", names); // Collection links vector to label
   auto mMult = Monitored::Collection("thrMult", mults);

   // Group fills each histogram with its own variables when it goes out of scope
   auto monInputs = Monitored::Group(m_monTool, bcid, mName, mMult);
}


void
LVL1CTP::CTPSimulationPhase2::fillOutputHistogram(const std::string& stage,
                                                  const std::vector<uint32_t>& words) const {

   // ctpIDs correspond to the bit positions in the TBP/TAP/TAV vectors
   // for the payload vector of words, find which ctpIDs are set and fill them into a histogram
   constexpr unsigned int bitsPerWord = LVL1::CTPDataformat::BITS_PER_WORD;
   std::vector<unsigned int> ids;
   for (unsigned int w = 0; w < words.size(); ++w) { // loop over words in the vector
      for (unsigned int b = 0; b < bitsPerWord; ++b) { // loop over bits in the word
         if (words[w] & (1u << b)) ids.push_back(w * bitsPerWord + b); // append the ctpID to ids if set
      }
   }
   auto mIds = Monitored::Collection(stage + "Id", ids);
   auto monStage = Monitored::Group(m_monTool, mIds);
}
