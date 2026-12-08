/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MISSINGETDQA_PHYSVALMETGM_H
#define MISSINGETDQA_PHYSVALMETGM_H 1

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "StoreGate/ReadHandleKey.h"

#include "MuonAnalysisInterfaces/IMuonSelectionTool.h"
#include "EgammaAnalysisInterfaces/IAsgElectronLikelihoodTool.h"
#include "EgammaAnalysisInterfaces/IAsgPhotonIsEMSelector.h"
#include "TauAnalysisTools/ITauSelectionTool.h"
#include "METInterface/IMETMaker.h"

#include "xAODEventInfo/EventInfo.h"
#include "xAODMuon/MuonContainer.h"
#include "xAODEgamma/ElectronContainer.h"
#include "xAODEgamma/PhotonContainer.h"
#include "xAODTau/TauJetContainer.h"
#include "xAODJet/JetContainer.h"
#include "xAODMissingET/MissingETContainer.h"
#include "xAODMissingET/MissingETAssociationMap.h"


namespace MissingEtDQA {

  class PhysValMETGM : public AthReentrantAlgorithm {

  public:
    using AthReentrantAlgorithm::AthReentrantAlgorithm;
    virtual StatusCode initialize() override;
    virtual StatusCode execute(const EventContext& ctx) const override;

  private:
    ToolHandle<GenericMonitoringTool> m_monTool{this, "MonTool", ""};

    ToolHandle<CP::IMuonSelectionTool> m_muonSelTool
      {this, "MuonSelectionTool", "", "Muon selection tool"};
    ToolHandle<IAsgElectronLikelihoodTool> m_elecSelLHTool
      {this, "ElectronLHSelectionTool", "", "Electron likelihood selection tool"};
    ToolHandle<IAsgPhotonIsEMSelector> m_photonSelIsEMTool
      {this, "PhotonIsEMSelectionTool", "", "Photon selection tool"};
    ToolHandle<TauAnalysisTools::ITauSelectionTool> m_tauSelTool
      {this, "TauSelectionTool", "", "Tau selection tool"};
    ToolHandle<IMETMaker> m_metmaker{this, "METMaker", ""};

    SG::ReadHandleKey<xAOD::EventInfo> m_eventInfoKey
      {this, "EventInfoKey", "EventInfo", "EventInfo container"};
    SG::ReadHandleKey<xAOD::MuonContainer> m_muonColl
      {this, "MuonContainer", "Muons", "Muon container"};
    SG::ReadHandleKey<xAOD::ElectronContainer> m_eleColl
      {this, "ElectronContainer", "Electrons", "Electron container"};
    SG::ReadHandleKey<xAOD::PhotonContainer> m_gammaColl
      {this, "PhotonContainer", "Photons", "Photon container"};
    SG::ReadHandleKey<xAOD::TauJetContainer> m_tauColl
      {this, "TauContainer", "Taus", "Electron container"};
    SG::ReadHandleKey<xAOD::JetContainer> m_jetColl
      {this, "JetContainer", "AntiKt4EMPFlowJets", "Jet container"};
    SG::ReadHandleKey<xAOD::MissingETContainer> m_coreMetKey
      {this, "CoreMET", "MET_Core_AntiKt4EMPFlow", "Core MissingET container"};
    SG::ReadHandleKey<xAOD::MissingETAssociationMap> m_metMapKey
      {this, "METAssociationMaps", "METAssoc_AntiKt4EMPFlow"};

    SG::ReadHandleKey<xAOD::MissingETContainer> m_truthMetKey
      {this, "TruthMETContainer", "MET_Truth"};

    Gaudi::Property<bool> m_isMC{this, "DoTruth", true};

  };
}
  
#endif
