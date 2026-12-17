/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef TRIGT1CTP_CTPTESTINPUTPRODUCER_H
#define TRIGT1CTP_CTPTESTINPUTPRODUCER_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "StoreGate/WriteHandleKey.h"

#include "xAODTrigger/GlobalCTP.h"

namespace LVL1CTP {

/**
 *   @short Produces fixed CTP inputs for testing CTPSimulationPhase2
 *
 *   Records an xAOD::GlobalCTP with known multiplicities for the Phase-2
 *   test menu every event. Used in the CTPSimulationPhase2Config self-test.
 */
class CTPTestInputProducer : public AthReentrantAlgorithm {
public:
   CTPTestInputProducer(const std::string& name, ISvcLocator* pSvcLocator);

   virtual StatusCode initialize() override;
   virtual StatusCode execute(const EventContext& context) const override;

private:
   /// Fixed GlobalCTP bit pattern matching the Phase-2 test menu
   static std::vector<uint64_t> globalCTPTestWords();

   /// Output GlobalCTP test input
   SG::WriteHandleKey<xAOD::GlobalCTP> m_oKeyGlobalCTP{
      this, "GlobalCTPOutput", "GlobalCTP",
      "Output key for xAOD::GlobalCTP test input"};
   /// TODO: Add MUCTPI input here
   /// TODO: Add LEMO input here
};

} // namespace LVL1CTP

#endif
