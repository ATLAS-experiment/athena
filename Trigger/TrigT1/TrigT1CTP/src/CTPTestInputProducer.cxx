/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "CTPTestInputProducer.h"

#include "xAODTrigger/GlobalCTPAuxInfo.h"
#include "L1CTCommon/CTP_Constants.h"

LVL1CTP::CTPTestInputProducer::CTPTestInputProducer(const std::string& name, ISvcLocator* pSvcLocator)
   : AthReentrantAlgorithm(name, pSvcLocator) {}

StatusCode LVL1CTP::CTPTestInputProducer::initialize() {
   ATH_CHECK(m_oKeyGlobalCTP.initialize());
   return StatusCode::SUCCESS;
}

StatusCode LVL1CTP::CTPTestInputProducer::execute(const EventContext& context) const {
   {
      auto obj = std::make_unique<xAOD::GlobalCTP>();
      auto aux = std::make_unique<xAOD::GlobalCTPAuxInfo>();
      obj->setStore(aux.get());
      obj->initialize(globalCTPTestWords());
      auto wh = SG::makeHandle(m_oKeyGlobalCTP, context);
      ATH_CHECK(wh.record(std::move(obj), std::move(aux)));
   }

   /// TODO: Add MUCTPI input here
   /// TODO: Add LEMO input here

   return StatusCode::SUCCESS;
}

// Known multiplicities on connector GlobalOpt0 (link 0, words[0]) for the Phase-2 test menu
std::vector<uint64_t> LVL1CTP::CTPTestInputProducer::globalCTPTestWords() {
   std::vector<uint64_t> words(LVL1::CTPConstants::GLOBAL_INPUT_NUM_WORDS, 0);
   words[0] |= (5ULL <<  0);  // eEM5:    startbit= 0, nbits=4, expected=5
   words[0] |= (3ULL <<  8);  // eEM9:    startbit= 8, nbits=3, expected=3
   words[0] |= (2ULL << 28);  // eEM24L:  startbit=28, nbits=2, expected=2
   words[0] |= (4ULL << 38);  // eTau12:  startbit=38, nbits=3, expected=4
   words[0] |= (1ULL << 51);  // eTau140: startbit=51, nbits=1, expected=1
   return words;
}
