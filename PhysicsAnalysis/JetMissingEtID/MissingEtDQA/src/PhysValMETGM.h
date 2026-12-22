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

#include <string>
#include <vector>


namespace MissingEtDQA {

  class PhysValMETGM : public AthReentrantAlgorithm {

  public:
    using AthReentrantAlgorithm::AthReentrantAlgorithm;
    virtual StatusCode initialize() override;
    virtual StatusCode execute(const EventContext& ctx) const override;

  private:
    // Object selection
    bool accept(const xAOD::Muon& mu) const;
    bool accept(const xAOD::Electron& el) const;
    bool accept(const xAOD::Photon& ph) const;
    bool accept(const xAOD::TauJet& tau) const;

    // MET building
    StatusCode buildFinalMET(xAOD::MissingETContainer& met) const;
    StatusCode selectJetsWithoutOR(const xAOD::MissingETAssociationMap& metMap,
                                   const xAOD::JetContainer& jets,
                                   const xAOD::MissingETContainer& coreMet,
                                   std::vector<const xAOD::Jet*>& selected) const;

    // Histogram filling
    void fillTerms(const xAOD::MissingETContainer& met, float eventWeight) const;
    void fillCorrelations(const xAOD::MissingETContainer& met, float eventWeight) const;
    void fillDeltaPhi(const xAOD::MissingETContainer& met, const xAOD::JetContainer& jets,
                      const xAOD::MuonContainer& muons, const xAOD::ElectronContainer& electrons,
                      float eventWeight) const;
    template <class Container>
    void fillDifference(const xAOD::MissingETContainer& met, const std::string& name,
                        const Container& inputs, float eventWeight) const;
    template <class Particle>
    void fillKinematics(const xAOD::MissingETContainer& met, const std::string& name,
                        float eventWeight) const;
    void fillSignificance(const xAOD::MissingETContainer& met, float eventWeight) const;
    void fillResiduals(const xAOD::MissingETContainer& met, const xAOD::MissingET& truth,
                       float eventWeight) const;
    StatusCode fillCaloMET(const xAOD::MissingETAssociationMap& metMap,
                           const xAOD::MissingETContainer& coreMet, float eventWeight) const;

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
      {this, "TauContainer", "TauJets", "Tau container"};
    SG::ReadHandleKey<xAOD::JetContainer> m_jetColl
      {this, "JetContainer", "AntiKt4EMPFlowJets", "Jet container"};
    SG::ReadHandleKey<xAOD::MissingETContainer> m_coreMetKey
      {this, "CoreMET", "MET_Core_AntiKt4EMPFlow", "Core MissingET container"};
    SG::ReadHandleKey<xAOD::MissingETAssociationMap> m_metMapKey
      {this, "METAssociationMaps", "METAssoc_AntiKt4EMPFlow"};

    SG::ReadHandleKey<xAOD::MissingETContainer> m_truthMetKey
      {this, "TruthMETContainer", "MET_Truth"};

    Gaudi::Property<bool> m_isMC{this, "DoTruth", true};
    Gaudi::Property<bool> m_isEMTopo{this, "IsEMTopo", false,
      "EMTopo jets: sets the default source of the cluster soft term and fills the MET_Calo histograms"};

  };
}
  
#endif
