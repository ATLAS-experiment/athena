/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef JETTAGDQA_PHYSVALBTAGGM_H
#define JETTAGDQA_PHYSVALBTAGGM_H 1

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "StoreGate/ReadHandleKey.h"

#include "InDetTrackSystematicsTools/IInDetTrackTruthOriginTool.h"
#include "FTagAnalysisInterfaces/IBTaggingSelectionTool.h"

#include "xAODJet/JetContainer.h"
#include "xAODTracking/TrackParticleContainer.h"
#include "xAODTracking/VertexContainer.h"
#include "xAODTruth/TruthVertexContainer.h"

namespace JetTagDQA {

  class PhysValBTagGM : public AthReentrantAlgorithm {
  public:
    using AthReentrantAlgorithm::AthReentrantAlgorithm;
    virtual StatusCode initialize() override;
    virtual StatusCode execute(const EventContext& ctx) const override;

  private:
    ToolHandle<GenericMonitoringTool> m_jetMonTool{this, "JetMonTool", ""};
    ToolHandle<GenericMonitoringTool> m_jetR10MonTool{this, "JetR10MonTool", ""};

    ToolHandle<InDet::IInDetTrackTruthOriginTool> m_trackTruthOriginTool
      {this, "trackTruthOriginTool", "InDet::InDetTrackTruthOriginTool"};
    ToolHandleArray<IBTaggingSelectionTool> m_cdiSelectionTools
      {this, "CDISelectionTools", {}, "Selection tools providing the cut values of CDITaggerName from the CDI, one per working point"};

    SG::ReadHandleKey<xAOD::JetContainer> m_jetKey
      {this, "JetContainer", "AntiKt4EMPFlowJets"};
    SG::ReadHandleKey<xAOD::JetContainer> m_jetR10Key
      {this, "JetContainerR10", "AntiKt4EMPFlowJets"};
    SG::ReadHandleKey<xAOD::JetContainer> m_truthJetKey
      {this, "TruthJetContainerName", "AntiKt4TruthJets"};

    SG::ReadHandleKey<xAOD::TrackParticleContainer> m_trkKey
      {this, "TrackContainerName", "InDetTrackParticles"};
    SG::ReadHandleKey<xAOD::VertexContainer> m_vtxKey
      {this, "VertexContainerName", "PrimaryVertices"};
    SG::ReadHandleKey<xAOD::TruthVertexContainer> m_truthVertexKey
      {this, "TruthPrimaryVertexContainerName", "TruthPrimaryVertices"};

    Gaudi::Property<bool> m_isMC{this, "isMC", true};
    Gaudi::Property<bool> m_onZprime{this, "OnZprime", false};
    Gaudi::Property<float> m_jetPtCutTtbar{this, "JetPtCutTtbar", 20000.};
    Gaudi::Property<float> m_jetPtCutZprime{this, "JetPtCutZprime", 400000};
    Gaudi::Property<float> m_jetPtCutR10{this, "JetPtCutR10", 200000};
    Gaudi::Property<float> m_jetEtaCut{this, "JetEtaCut", 2.5};
    Gaudi::Property<bool> m_useJvtProxy{this, "UseJvtProxy", false};
    Gaudi::Property<std::string> m_GN3XPV01Name{this, "GN3XPV01TaggerName", "GN3XPV01"};

    Gaudi::Property<std::map<std::string, std::string>> m_taggerDecorations
      {this, "TaggerDecorations", {},
       "Decoration prefix of each small-R tagger, keyed by the name its histograms carry"};
    Gaudi::Property<std::map<std::string, double>> m_taggerFractionC
      {this, "TaggerFractionC", {},
       "c-fraction of each small-R discriminant, unused where a selection tool provides it"};
    Gaudi::Property<std::map<std::string, double>> m_taggerFractionTau
      {this, "TaggerFractionTau", {},
       "tau-fraction of each small-R discriminant, unused where a selection tool provides it"};
    Gaudi::Property<std::map<std::string, double>> m_taggerWorkingPoints
      {this, "TaggerWorkingPoints", {},
       "Cut value of each working point, keyed by tagger and working point label as <tagger>_<wp>"};
    Gaudi::Property<std::vector<std::string>> m_cdiWorkingPoints
      {this, "CDIWorkingPoints", {}, "Working point labels of CDISelectionTools"};
    Gaudi::Property<std::string> m_cdiTaggerName
      {this, "CDITaggerName", "",
       "Tagger whose working points come from the CDI through CDISelectionTools"};
    Gaudi::Property<std::map<std::string, double>> m_GN3XPV01HbbFractions
      {this, "GN3XPV01HbbFractions", {},
       "Background fractions of the GN3XPV01 Hbb discriminant, empty to disable"};
    Gaudi::Property<std::map<std::string, double>> m_GN3XPV01HccFractions
      {this, "GN3XPV01HccFractions", {},
       "Background fractions of the GN3XPV01 Hcc discriminant, empty to disable"};

    void fillJets(const xAOD::JetContainer& jets) const;
    void fillJetsR10(const xAOD::JetContainer& jets) const;

  };
}
 
#endif
