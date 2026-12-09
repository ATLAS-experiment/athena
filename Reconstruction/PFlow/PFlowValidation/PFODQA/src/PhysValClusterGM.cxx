/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValClusterGM.h"
#include "AthenaMonitoringKernel/Monitored.h"

StatusCode PhysValClusterGM::initialize()
{
   ATH_CHECK(m_monTool.retrieve());

   ATH_CHECK(m_clusterContainerName.initialize());
   ATH_CHECK(m_eventInfoName.initialize());

   return StatusCode::SUCCESS;
}

StatusCode PhysValClusterGM::execute(const EventContext& ctx) const
{
  SG::ReadHandle<xAOD::CaloClusterContainer> clusters(m_clusterContainerName, ctx);
  SG::ReadHandle<xAOD::EventInfo> evt(m_eventInfoName, ctx);

  return StatusCode::SUCCESS;
}
