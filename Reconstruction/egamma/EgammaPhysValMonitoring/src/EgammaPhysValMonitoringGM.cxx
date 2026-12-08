/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "EgammaPhysValMonitoringGM.h"
#include "AthenaMonitoringKernel/Monitored.h"


namespace EgammaPhysValMonitoring {

  StatusCode EgammaPhysValMonitoringGM::initialize()
  {
    ATH_CHECK(m_photonMonTool.retrieve());
    ATH_CHECK(m_eleMonTool.retrieve());
    ATH_CHECK(m_lrtEleMonTool.retrieve());
    ATH_CHECK(m_fwdEleMonTool.retrieve());

    ATH_CHECK(m_eventInfoContainerKey.initialize());
    ATH_CHECK(m_photonContainerKey.initialize());
    ATH_CHECK(m_electronContainerKey.initialize());
    ATH_CHECK(m_lrtElectronContainerKey.initialize(!m_lrtElectronContainerKey.empty()));
    ATH_CHECK(m_fwdElectronContainerKey.initialize());
    
    ATH_CHECK(m_truthParticleContainerKey.initialize(m_isMC));
    ATH_CHECK(m_egammaTruthContainerKey.initialize(m_isMC));

    return StatusCode::SUCCESS;
  }

   StatusCode EgammaPhysValMonitoringGM::execute(const EventContext& ctx) const
  {
    SG::ReadHandle<xAOD::EventInfo> eventInfo(m_eventInfoContainerKey, ctx);

    SG::ReadHandle<xAOD::PhotonContainer> photons(m_photonContainerKey, ctx);
    fillPhotons(*photons, *eventInfo);
    
    SG::ReadHandle<xAOD::ElectronContainer> electrons(m_electronContainerKey, ctx);
    fillElectrons(*electrons, *eventInfo);

    SG::ReadHandle<xAOD::ElectronContainer> fwdElectrons(m_fwdElectronContainerKey, ctx);
    fillFwdElectrons(*fwdElectrons, *eventInfo);

    if(!m_lrtElectronContainerKey.empty()){
      SG::ReadHandle<xAOD::ElectronContainer> lrtElectrons(m_lrtElectronContainerKey, ctx);
      fillLRTElectrons(*lrtElectrons, *eventInfo);
    }

    return StatusCode::SUCCESS;
  }

  void EgammaPhysValMonitoringGM::fillPhotons
  (const xAOD::PhotonContainer& /*photons*/, const xAOD::EventInfo& /*evt*/) const
  {

  }

  void EgammaPhysValMonitoringGM::fillElectrons
  (const xAOD::ElectronContainer& /*electrons*/, const xAOD::EventInfo& /*evt*/) const
  {

  }

  void EgammaPhysValMonitoringGM::fillFwdElectrons
  (const xAOD::ElectronContainer& /*electrons*/, const xAOD::EventInfo& /*evt*/) const
  {

  }

  void EgammaPhysValMonitoringGM::fillLRTElectrons
  (const xAOD::ElectronContainer& /*electrons*/, const xAOD::EventInfo& /*evt*/) const
  {

  }
}
