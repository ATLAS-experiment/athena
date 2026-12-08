/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef EGAMMAPHYSVALMONITORING_EGAMMAPHYVALMONITORINGGM_H
#define EGAMMAPHYSVALMONITORING_EGAMMAPHYVALMONITORINGGM_H 1

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "StoreGate/ReadHandleKey.h"

#include "xAODEventInfo/EventInfo.h"
#include "xAODEgamma/PhotonContainer.h"
#include "xAODEgamma/ElectronContainer.h"
#include "xAODTruth/TruthParticleContainer.h"


namespace EgammaPhysValMonitoring {
  
  class EgammaPhysValMonitoringGM : public AthReentrantAlgorithm {
  public:
    using AthReentrantAlgorithm::AthReentrantAlgorithm;
    virtual StatusCode initialize() override;
    virtual StatusCode execute(const EventContext& ctx) const override;

  private:
    ToolHandle<GenericMonitoringTool> m_eleMonTool{this, "EleMonTool", ""};
    ToolHandle<GenericMonitoringTool> m_photonMonTool{this, "PhotonMonTool", ""};
    ToolHandle<GenericMonitoringTool> m_lrtEleMonTool{this, "LRTEleMonTool", ""};
    ToolHandle<GenericMonitoringTool> m_fwdEleMonTool{this, "FwdEleMonTool", ""};
    
    SG::ReadHandleKey<xAOD::EventInfo> m_eventInfoContainerKey
      {this, "EventInfoContainerName", "EventInfo", "Input event information container"};
    SG::ReadHandleKey<xAOD::PhotonContainer> m_photonContainerKey
      {this, "PhotonContainerName", "Photons", "Input photon container"};
    SG::ReadHandleKey<xAOD::ElectronContainer> m_electronContainerKey
      {this, "ElectronContainerName", "Electrons", "Input electron container"};
    SG::ReadHandleKey<xAOD::ElectronContainer> m_lrtElectronContainerKey
      {this, "LRTElectronContainerName", "", "Input LRT electron container"};
    SG::ReadHandleKey<xAOD::ElectronContainer> m_fwdElectronContainerKey
      {this, "ElectronContainerFrwdName", "ForwardElectrons", "Input forward electron container"};
    SG::ReadHandleKey<xAOD::TruthParticleContainer> m_truthParticleContainerKey
      {this, "TruthParticleContainerName", "TruthParticles", "Input global truth particles"};
    SG::ReadHandleKey<xAOD::TruthParticleContainer> m_egammaTruthContainerKey
      {this, "EgammaTruthContainerName", "egammaTruthParticles", "Input egamma truth particles"};

    Gaudi::Property<bool> m_isMC {this, "isMC", false};
    Gaudi::Property<bool> m_useOQQuality
      {this, "useOQQuality", false, "Use OQ quality cuts"};


    void fillPhotons(const xAOD::PhotonContainer& photons,
		     const xAOD::EventInfo& evt) const;
    void fillElectrons(const xAOD::ElectronContainer& electrons,
		       const xAOD::EventInfo& evt) const;
    void fillFwdElectrons(const xAOD::ElectronContainer& electrons,
			  const xAOD::EventInfo& evt) const;
    void fillLRTElectrons(const xAOD::ElectronContainer& electrons,
			  const xAOD::EventInfo& evt) const;

  };
}

#endif
