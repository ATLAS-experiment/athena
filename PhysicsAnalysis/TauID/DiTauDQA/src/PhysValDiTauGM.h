/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef DITAUDQA_PHYSVALDITAUGM_H
#define DITAUDQA_PHYSVALDITAUGM_H

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "StoreGate/ReadHandleKey.h"

#include "TauAnalysisTools/IDiTauSelectionTool.h"
#include "TauAnalysisTools/IDiTauTruthMatchingTool.h"

#include "xAODTau/DiTauJetContainer.h"


class PhysValDiTauGM : public AthReentrantAlgorithm {
 public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

 private:
  ToolHandle<GenericMonitoringTool> m_monTool{this, "MonTool", ""};

  ToolHandle<TauAnalysisTools::IDiTauSelectionTool> m_nomiDiTauSel
    {this, "NominalDiTauSelectionTool",
	"TauAnalysisTools::DiTauSelectionTool/NominalDiTauSelectionTool"};
  ToolHandle<TauAnalysisTools::IDiTauTruthMatchingTool> m_truthTool
    {this, "DiTauTruthMatchingTool",
	"TauAnalysisTools::DiTauTruthMatchingTool/DiTauTruthMatchingTool"};

  //container name
  SG::ReadHandleKey<xAOD::DiTauJetContainer> m_ditauContainerKey
    {this, "DiTauContainerName", "DiTauJets", "Input ditau container key" }; 

  // decoration name
  SG::ReadDecorHandleKey<xAOD::DiTauJetContainer> m_IsTruthHadronicKey
    {this, "IsTruthHadronicDecorKey", m_ditauContainerKey, "IsTruthHadronic",
	"IsTruthHadronic decoration key"};

  Gaudi::Property<bool> m_isMC{this, "isMC", false};
};

#endif
