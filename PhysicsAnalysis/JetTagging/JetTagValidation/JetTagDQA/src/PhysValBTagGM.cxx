/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValBTagGM.h"
#include "AthenaMonitoringKernel/Monitored.h"


namespace JetTagDQA {

  StatusCode PhysValBTagGM::initialize()
  {
    ATH_CHECK(m_jetMonTool.retrieve());
    ATH_CHECK(m_jetR10MonTool.retrieve());

    if(m_isMC) ATH_CHECK(m_trackTruthOriginTool.retrieve());

    ATH_CHECK(m_cdiSelectionTools.retrieve());
    if (m_cdiSelectionTools.size() != m_cdiWorkingPoints.size()) {
      ATH_MSG_ERROR("CDISelectionTools and CDIWorkingPoints need to have the same length");
      return StatusCode::FAILURE;
    }
    std::map<std::string, double> cdiWorkingPoints;
    for (std::size_t i = 0; i < m_cdiSelectionTools.size(); ++i) {
      double cut = 0;
      if (m_cdiSelectionTools[i]->getCutValue(0., cut) != CP::CorrectionCode::Ok) {
	ATH_MSG_ERROR("Cannot get the " << m_cdiTaggerName << " cut value for working point " << m_cdiWorkingPoints[i]);
	return StatusCode::FAILURE;
      }
      cdiWorkingPoints.emplace(m_cdiWorkingPoints[i], cut);
    }

    ATH_CHECK(m_jetKey.initialize());
    ATH_CHECK(m_jetR10Key.initialize());
    ATH_CHECK(m_truthJetKey.initialize(m_isMC && m_useJvtProxy));

    ATH_CHECK(m_trkKey.initialize());
    ATH_CHECK(m_vtxKey.initialize());
    ATH_CHECK(m_truthVertexKey.initialize(m_isMC));

    return StatusCode::SUCCESS;
  }

  StatusCode PhysValBTagGM::execute(const EventContext& ctx) const
  {
    SG::ReadHandle<xAOD::JetContainer> jets(m_jetKey, ctx);
    SG::ReadHandle<xAOD::JetContainer> jetsR10(m_jetR10Key, ctx);
  
    SG::ReadHandle<xAOD::TrackParticleContainer> tracks(m_trkKey, ctx);
    SG::ReadHandle<xAOD::VertexContainer> vertices(m_vtxKey, ctx);

    fillJets(*jets);
    fillJetsR10(*jetsR10);

    return StatusCode::SUCCESS;
  }

  void PhysValBTagGM::fillJets(const xAOD::JetContainer& /*jets*/) const
  {

  }

  void PhysValBTagGM::fillJetsR10(const xAOD::JetContainer& /*jets*/) const
  {

  }
}
