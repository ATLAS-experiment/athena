/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValDiTauGM.h"
#include "AthenaMonitoringKernel/Monitored.h"

StatusCode PhysValDiTauGM::initialize()
{
   ATH_CHECK(m_monTool.retrieve());

   if(m_isMC) ATH_CHECK(m_truthTool.retrieve());
   ATH_CHECK(m_nomiDiTauSel.retrieve());

   ATH_CHECK(m_ditauContainerKey.initialize());
   ATH_CHECK(m_IsTruthHadronicKey.initialize(m_isMC));

   return StatusCode::SUCCESS;
}

StatusCode PhysValDiTauGM::execute(const EventContext& ctx) const
{
  SG::ReadHandle<xAOD::DiTauJetContainer> ditaus(m_ditauContainerKey, ctx);

  return StatusCode::SUCCESS;
}
