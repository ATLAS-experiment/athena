/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValTauGM.h"
#include "AthenaMonitoringKernel/Monitored.h"

StatusCode PhysValTauGM::initialize()
{
   ATH_CHECK(m_monTool.retrieve());

   if(m_isMC) ATH_CHECK(m_truthTool.retrieve());
   ATH_CHECK(m_primTauSel.retrieve());
   ATH_CHECK(m_nomiTauSel.retrieve());

   ATH_CHECK(m_tauContainerKey.initialize());
   ATH_CHECK(m_truthTauContainerKey.initialize(m_isMC));
   ATH_CHECK(m_IsTruthMatchedKey.initialize(m_isMC));
   ATH_CHECK(m_IsHadronicTauKey.initialize(m_isMC));

   return StatusCode::SUCCESS;
}

StatusCode PhysValTauGM::execute(const EventContext& ctx) const
{
  SG::ReadHandle<xAOD::TauJetContainer> taus(m_tauContainerKey, ctx);

  return StatusCode::SUCCESS;
}
