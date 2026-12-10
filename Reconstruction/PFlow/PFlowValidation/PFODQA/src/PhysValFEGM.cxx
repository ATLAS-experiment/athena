/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValFEGM.h"
#include "AthenaMonitoringKernel/Monitored.h"
#include "StoreGate/ReadHandle.h"
#include "StoreGate/ReadDecorHandle.h"


StatusCode PhysValFEGM::initialize()
{
   ATH_CHECK(m_monTool.retrieve());

   ATH_CHECK(m_vertexContainerReadHandleKey.initialize(!m_useNeutralFE));

   ATH_CHECK(m_FEContainerHandleKey.initialize());

   ATH_CHECK(m_muonChargedFEReadHandleKey.initialize(!m_useNeutralFE));
   ATH_CHECK(m_muonNeutralFEReadHandleKey.initialize(m_useNeutralFE));
   ATH_CHECK(m_electronChargedFEReadHandleKey.initialize(!m_useNeutralFE));
   ATH_CHECK(m_electronNeutralFEReadHandleKey.initialize(m_useNeutralFE));
   ATH_CHECK(m_photonChargedFEReadHandleKey.initialize(!m_useNeutralFE));
   ATH_CHECK(m_photonNeutralFEReadHandleKey.initialize(m_useNeutralFE));
   ATH_CHECK(m_tauJetChargedFEReadHandleKey.initialize(!m_useNeutralFE));
   ATH_CHECK(m_tauJetNeutralFEReadHandleKey.initialize(m_useNeutralFE));
   
   ATH_CHECK(m_eventInfoReadHandleKey.initialize());

   return StatusCode::SUCCESS;
}

StatusCode PhysValFEGM::execute(const EventContext& ctx) const
{
  SG::ReadHandle<xAOD::EventInfo> evt(m_eventInfoReadHandleKey, ctx);

  SG::ReadHandle<xAOD::FlowElementContainer> FEContainerReadHandle
    (m_FEContainerHandleKey, ctx);

  SG::ReadDecorHandle <xAOD::MuonContainer, std::vector<ElementLink<xAOD::FlowElementContainer> > > MuonContainerReadDecorHandle
    (m_useNeutralFE ? m_muonNeutralFEReadHandleKey : m_muonChargedFEReadHandleKey, ctx);
  SG::ReadDecorHandle <xAOD::ElectronContainer, std::vector<ElementLink<xAOD::FlowElementContainer> > > ElectronContainerReadDecorHandle
    (m_useNeutralFE ? m_electronNeutralFEReadHandleKey : m_electronChargedFEReadHandleKey, ctx);
  SG::ReadDecorHandle <xAOD::PhotonContainer, std::vector<ElementLink<xAOD::FlowElementContainer> > > PhotonContainerReadDecorHandle
    (m_useNeutralFE ? m_photonNeutralFEReadHandleKey : m_photonChargedFEReadHandleKey, ctx);
  SG::ReadDecorHandle <xAOD::TauJetContainer, std::vector<ElementLink<xAOD::FlowElementContainer> > > TauJetContainerReadDecorHandle
    (m_useNeutralFE ? m_tauJetNeutralFEReadHandleKey : m_tauJetChargedFEReadHandleKey, ctx);

  return StatusCode::SUCCESS;
}
