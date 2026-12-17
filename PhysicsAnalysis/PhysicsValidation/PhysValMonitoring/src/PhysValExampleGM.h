/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef PHYSVALMONITORING_PHYSVALEXAMPLEGM_H
#define PHYSVALMONITORING_PHYSVALEXAMPLEGM_H 1

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "StoreGate/ReadHandleKey.h"

#include "xAODEventInfo/EventInfo.h"
#include "xAODBase/IParticleContainer.h"
#include "xAODJet/JetContainer.h"
#include "xAODEgamma/ElectronContainer.h"
#include "xAODEgamma/PhotonContainer.h"
#include "xAODMuon/MuonContainer.h"
#include "xAODTau/TauJetContainer.h"
#include "xAODTracking/TrackParticleContainer.h"
#include "xAODTracking/VertexContainer.h"
#include "xAODMissingET/MissingETContainer.h"


#include <string>

class PhysValExampleGM : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

private:
  ToolHandle<GenericMonitoringTool> m_evtMonTool{this, "EventInfoMonTool", ""};
  ToolHandle<GenericMonitoringTool> m_jetMonTool{this, "JetMonTool", ""};
  ToolHandle<GenericMonitoringTool> m_eleMonTool{this, "EleMonTool", ""};
  ToolHandle<GenericMonitoringTool> m_photonMonTool{this, "PhotonMonTool", ""};
  ToolHandle<GenericMonitoringTool> m_muonMonTool{this, "MuonMonTool", ""};
  ToolHandle<GenericMonitoringTool> m_tauMonTool{this, "TauMonTool", ""};
  ToolHandle<GenericMonitoringTool> m_trkVtxMonTool{this, "TrkVtxMonTool", ""};
  ToolHandle<GenericMonitoringTool> m_metMonTool{this, "METMonTool", ""};

  SG::ReadHandleKey<xAOD::EventInfo> m_eventInfoKey{this, "EventInfo", "EventInfo"};
  SG::ReadHandleKey<xAOD::JetContainer> m_jetKey
    {this, "JetContainerName", "AntiKt4EMTopoJets"};
  SG::ReadHandleKey<xAOD::ElectronContainer> m_eleKey
    {this, "ElectronContainerName", "Electrons"};
  SG::ReadHandleKey<xAOD::PhotonContainer> m_photonKey
    {this, "PhotonContainerName", "Photons"};
  SG::ReadHandleKey<xAOD::MuonContainer> m_muonKey
    {this, "MuonContainerName", "Muons"};
  SG::ReadHandleKey<xAOD::TauJetContainer> m_tauKey
    {this, "TauContainerName", "TauJets"};
  SG::ReadHandleKey<xAOD::TrackParticleContainer> m_trkKey
    {this, "TrackContainerName", "InDetTrackParticles"};
  SG::ReadHandleKey<xAOD::VertexContainer> m_vtxKey
    {this, "VertexContainerName", "PrimaryVertices"};
  SG::ReadHandleKey<xAOD::MissingETContainer> m_metKey
    {this, "METContainerName", "MET_RefFinal"};

  Gaudi::Property<bool> m_doExJet{this, "DoExJet", true};
  Gaudi::Property<bool> m_doExMET{this, "DoExMET", true};
  Gaudi::Property<bool> m_doExTau{this, "DoExTau", true};

  void fill(const xAOD::EventInfo& evt) const;
  void fill(const xAOD::IParticleContainer& particles, const std::string& type,
	    const xAOD::EventInfo& evt) const;
  void fill(const xAOD::TrackParticleContainer& tracks,
	    const xAOD::VertexContainer& vertices,
	    const xAOD::EventInfo& evt) const;
  void fill(const xAOD::MissingET& met,
	    const xAOD::EventInfo& evt) const;

};


#endif
