/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef PFODQA_PHYSVALFEGM_H
#define PFODQA_PHYSVALFEGM_H

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "StoreGate/ReadHandleKey.h"

#include "xAODTracking/VertexContainer.h"
#include "xAODPFlow/FlowElementContainer.h"
#include "xAODMuon/MuonContainer.h"
#include "xAODEgamma/ElectronContainer.h"
#include "xAODEgamma/PhotonContainer.h"
#include "xAODTau/TauJetContainer.h"
#include "xAODEventInfo/EventInfo.h"

class PhysValFEGM : public AthReentrantAlgorithm {
 public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

 private:
  ToolHandle<GenericMonitoringTool> m_monTool{this, "MonTool", ""};

  /** ReadHandle to retrieve xAOD::VertexContainer */
  SG::ReadHandleKey<xAOD::VertexContainer> m_vertexContainerReadHandleKey
    {this, "primaryVerticesName", "PrimaryVertices",
	"ReadHandleKey for the PrimaryVertices container"};

  /** ReadHandle to retrieve xAOD::FlowElementContainer (charged) */
  SG::ReadHandleKey<xAOD::FlowElementContainer> m_FEContainerHandleKey
    {this, "FlowElementContainerName", "JetETMissChargedFlowElements",
	"ReadHandleKey for the FE container"};  

  /** Read key for getting charged Flow Element link decorations to muons **/
  SG::ReadDecorHandleKey<xAOD::MuonContainer> m_muonChargedFEReadHandleKey
    {this, "MuonContainer_chargedFELinks", "Muons.chargedFELinks",
	"ReadHandleKey for muon link to charged FlowElements"};

  /** Read key for getting neutral Flow Element link decorations to muons **/
  SG::ReadDecorHandleKey<xAOD::MuonContainer> m_muonNeutralFEReadHandleKey
    {this, "MuonContainer_neutralFELinks", "Muons.neutralFELinks",
	"ReadHandleKey for muon links to neutral FlowElement"}; 

  /** Read key for getting charged Flow Element link decorations to electrons **/
  SG::ReadDecorHandleKey<xAOD::ElectronContainer> m_electronChargedFEReadHandleKey
    {this, "ElectronContainer_chargedFELinks", "Electrons.chargedFELinks",
	"ReadHandleKey for electron link to charged FlowElements"};

  /** Read key for getting neutral Flow Element link decorations to electrons **/
  SG::ReadDecorHandleKey<xAOD::ElectronContainer> m_electronNeutralFEReadHandleKey
    {this, "ElectronContainer_neutralFELinks"," Electrons.neutralFELinks",
	"ReadHandleKey for electron links to neutral FlowElement"}; 

  /** Read key for getting charged Flow Element link decorations to photons **/
  SG::ReadDecorHandleKey<xAOD::PhotonContainer> m_photonChargedFEReadHandleKey
    {this, "PhotonContainer_chargedFELinks", "Photons.chargedFELinks",
	"ReadHandleKey for photon link to charged FlowElements"};

  /** Read key for getting neutral Flow Element link decorations to photons **/
  SG::ReadDecorHandleKey<xAOD::PhotonContainer> m_photonNeutralFEReadHandleKey
    {this, "PhotonContainer_neutralFELinks", "Photons.neutralFELinks",
	"ReadHandleKey for photon links to neutral FlowElement"};   

  /** Read key for getting charged Flow Element link decorations to taus **/
  SG::ReadDecorHandleKey<xAOD::TauJetContainer> m_tauJetChargedFEReadHandleKey
    {this, "TauJetContainer_chargedFELinks", "TauJets.chargedFELinks",
	"ReadHandleKey for tau link to charged FlowElements"};

  /** Read key for getting neutral Flow Element link decorations to taus **/
  SG::ReadDecorHandleKey<xAOD::TauJetContainer> m_tauJetNeutralFEReadHandleKey
    {this, "TauJetContainer_neutralFELinks", "TauJets.neutralFELinks",
	"ReadHandleKey for tau links to neutral FlowElement"};    

  /** ReadHandleKey for EventInfo */
  SG::ReadHandleKey<xAOD::EventInfo> m_eventInfoReadHandleKey
    {this, "EventInfoName", "EventInfo", "ReadHandleKey for EventInfo"};

  /** Select whether to use neutral or charged FE */
  Gaudi::Property<bool> m_useNeutralFE{this, "useNeutralFE", false,
    "Select whether to use neutral or charged FE"};

};
  
#endif
