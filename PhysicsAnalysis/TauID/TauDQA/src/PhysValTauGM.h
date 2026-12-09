/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TAUDQA_PHYSVALTAUGM_H
#define TAUDQA_PHYSVALTAUGM_H

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "StoreGate/ReadHandleKey.h"

#include "TauAnalysisTools/ITauTruthMatchingTool.h"
#include "TauAnalysisTools/ITauSelectionTool.h"

#include "xAODTau/TauJetContainer.h"
#include "xAODTruth/TruthParticleContainer.h"

class PhysValTauGM : public AthReentrantAlgorithm {
 public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

 private:
  ToolHandle<GenericMonitoringTool> m_monTool{this, "MonTool", ""};

  // Tool used for truth-matching
  ToolHandle<TauAnalysisTools::ITauTruthMatchingTool> m_truthTool
    {this, "TauTruthMatchingTool",
	"TauAnalysisTools::TauTruthMatchingTool/TauTruthMatchingTool"};
  // Tool used to select "primitive" and "nominal" taus
  ToolHandle<TauAnalysisTools::ITauSelectionTool> m_primTauSel
    {this, "PrimitiveTauSelectionTool",
	"TauAnalysisTools::TauSelectionTool/PrimitiveTauSelectionTool"};
  ToolHandle<TauAnalysisTools::ITauSelectionTool> m_nomiTauSel
    {this, "NominalTauSelectionTool",
	"TauAnalysisTools::TauSelectionTool/NominalTauSelectionTool"};

  //container name
  SG::ReadHandleKey<xAOD::TauJetContainer> m_tauContainerKey
    {this, "TauContainerName", "TauJets", "Input tau container key"};
  SG::ReadHandleKey<xAOD::TruthParticleContainer> m_truthTauContainerKey
    {this, "TruthTauContainerName", "TruthTaus", "Input truth tau container key"};

  // decoration name
  SG::ReadDecorHandleKey<xAOD::TauJetContainer> m_IsTruthMatchedKey
    {this, "IsTruthMatchedDecorKey", m_tauContainerKey, "IsTruthMatched",
	"IsTruthMatched decoration key"};
  SG::ReadDecorHandleKey<xAOD::TruthParticleContainer> m_IsHadronicTauKey
    {this, "IsHadronicTauDecorKey", m_truthTauContainerKey, "IsHadronicTau",
	"IsHadronicTau decoration key"};

  Gaudi::Property<bool> m_isMC{this, "isMC", false};

};

#endif
