/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef TRIGT1CTP_CTPSIMULATIONPHASE2_H
#define TRIGT1CTP_CTPSIMULATIONPHASE2_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"

#include "TrigT1Interfaces/TrigT1CaloDefs.h"
#include "TrigT1Interfaces/TrigT1StoreGateKeys.h"

#include "xAODTrigger/GlobalCTP.h"
#include "xAODTrigger/CTPResult.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"

#include "TrigConfData/L1Menu.h"
#include "TrigConfData/L1BunchGroupSet.h"
#include "TrigConfData/L1PrescalesSet.h"

#include "ItemMap.h"
#include "ThresholdMap.h"
#include "ResultBuilderPhase2.h"

#include "AthenaKernel/IAthRNGSvc.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "GaudiKernel/ServiceHandle.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace LVL1CTP {

   /**
    *   @short Phase-2 CTP simulation
    *
    *   Reads the input multiplicities from xAOD objects, adds the internal triggers (bunch
    *   groups, randoms), evaluates the L1 menu items with optional prescales,
    *   and records the result as an xAOD::CTPResult.
    */
   class CTPSimulationPhase2 : public ::AthReentrantAlgorithm {

   public:

      CTPSimulationPhase2( const std::string& name, ISvcLocator* pSvcLocator );

      virtual StatusCode initialize() override;
      virtual StatusCode start() override;
      virtual StatusCode execute( const EventContext& context ) const override;

   private:
      StatusCode extractMultiplicities(std::map<std::string, unsigned int>& thrMultiMap,
                                       const EventContext& context) const;

      template<typename T>
      StatusCode extractMultiplicitiesFromObject(const T& obj,
                                                 const TrigConf::L1Menu& l1menu,
                                                 std::map<std::string, unsigned int>& thrMultiMap) const;

      StatusCode simulateItems(const std::map<std::string, unsigned int>& thrMultiMap,
                               std::vector<uint32_t>& tbp,
                               std::vector<uint32_t>& tap,
                               std::vector<uint32_t>& tav,
                               const EventContext& context) const;

      StatusCode addInternalTriggerMultiplicities(std::map<std::string, unsigned int>& thrMultiMap,
                                                  const EventContext& context) const;

      void fillInputHistograms(const std::map<std::string, unsigned int>& thrMultiMap,
                               const EventContext& context) const;

      void fillOutputHistogram(const std::string& stage,
                               const std::vector<uint32_t>& words) const;

      ToolHandle<LVL1CTP::ResultBuilderPhase2> m_resultBuilder {
         this, "ResultBuilder", "LVL1CTP::ResultBuilderPhase2/ResultBuilderPhase2", "Builds the CTP result"
      };

      ServiceHandle<IAthRNGSvc> m_rngSvc { this, "AthRNGSvc", "AthRNGSvc", "Random number service" };

      ToolHandle<GenericMonitoringTool> m_monTool { this, "MonTool", "", "Monitoring tool" };

      SG::ReadHandleKey<xAOD::GlobalCTP> m_iKeyGlobalCTP { this, "GlobalCTPInput", "", "Input from Global CTP" };
      /// TODO: Add MUCTPI input here
      /// TODO: Add LEMO input here

      SG::WriteHandleKey<xAOD::CTPResult> m_oKeyCTPResult {
         this, "CTPResultOutput", LVL1CTP::DEFAULT_CTPResultOutputLocation, "Output of CTPResult (sim)"
      };

      Gaudi::Property<bool>         m_isData               { this, "IsData",                false,   "Emulate CTP as part of MC or rerun on data" };
      Gaudi::Property<bool>         m_forceBunchGroupPattern { this, "ForceBunchGroupPattern", true, "When true, ignore bunchgroups and use BunchGroupPattern" };
      Gaudi::Property<unsigned int> m_bunchGroupPattern    { this, "BunchGroupPattern",      0x0003u, "Bunchgroup pattern applied each event (bit x = bunchgroup x)" };
      Gaudi::Property<bool>         m_applyPrescales       { this, "ApplyPrescales",         false, "Apply item prescales from the L1PrescalesSet; when false all items passing TBP also pass TAP" };

      const TrigConf::L1Menu*          m_l1menu { nullptr };
      std::map<std::string, unsigned int> m_zeroThrMultiMap;   //!< every menu threshold at multiplicity 0, filled in start()

      SG::ReadCondHandleKey<TrigConf::L1BunchGroupSet> m_bgKey {
         this, "L1BunchGroup", "L1BunchGroup", "L1BunchGroupSet key name"
      };

      SG::ReadCondHandleKey<TrigConf::L1PrescalesSet> m_l1PrescalesKey {
         this, "L1Prescales", "L1Prescales", "L1PrescalesSet key name"
      };

   };

} // namespace LVL1CTP

#endif
