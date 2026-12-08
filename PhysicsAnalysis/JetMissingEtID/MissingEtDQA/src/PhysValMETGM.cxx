/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValMETGM.h"
#include "AthenaMonitoringKernel/Monitored.h"


namespace MissingEtDQA {

  StatusCode PhysValMETGM::initialize()
  {
    ATH_CHECK(m_monTool.retrieve());

    ATH_CHECK(m_muonSelTool.retrieve());
    ATH_CHECK(m_elecSelLHTool.retrieve());
    ATH_CHECK(m_photonSelIsEMTool.retrieve());
    ATH_CHECK(m_tauSelTool.retrieve());
    ATH_CHECK(m_metmaker.retrieve());

    ATH_CHECK(m_eventInfoKey.initialize());
    ATH_CHECK(m_muonColl.initialize());
    ATH_CHECK(m_eleColl.initialize());
    ATH_CHECK(m_gammaColl.initialize());
    ATH_CHECK(m_tauColl.initialize());
    ATH_CHECK(m_jetColl.initialize());
    ATH_CHECK(m_coreMetKey.initialize());
    ATH_CHECK(m_metMapKey.initialize());
    ATH_CHECK(m_truthMetKey.initialize(m_isMC));

    return StatusCode::SUCCESS;
  }


  StatusCode PhysValMETGM::execute(const EventContext& ctx) const
  {
    SG::ReadHandle<xAOD::EventInfo> eventInfo(m_eventInfoKey, ctx);

    SG::ReadHandle<xAOD::MuonContainer> muons(m_muonColl, ctx);
    SG::ReadHandle<xAOD::ElectronContainer> electrons(m_eleColl, ctx);
    SG::ReadHandle<xAOD::PhotonContainer> photons(m_gammaColl, ctx);
    SG::ReadHandle<xAOD::TauJetContainer> taus(m_tauColl, ctx);
    SG::ReadHandle<xAOD::JetContainer> jets(m_jetColl, ctx);

    SG::ReadHandle<xAOD::MissingETContainer> coreMet(m_coreMetKey, ctx);
    SG::ReadHandle<xAOD::MissingETAssociationMap> metMap(m_metMapKey, ctx);
 
    return StatusCode::SUCCESS;
  }
}
