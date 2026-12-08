/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "L1MDTValidation.h"
#include "MDTCandidateTester.h"
#include "RPCCandidateTester.h"
#include "MDTCandValInfoTester.h"
#include "MuonPRDTest/ParticleVariables.h"
#include "MuonPRDTest/SegmentVariables.h"
#include "MuonPRDTestR4/MdtDriftCircleVariables.h"

#include <memory>

namespace L1Muon {

  StatusCode L1MDTValidation::initialize() {
    ATH_MSG_DEBUG("Initializing L1MDTValidation " << name() << "...");
    m_tree.addBranch(std::make_shared<MuonPRDTest::ParticleVariables>(m_tree, m_truthMuonCont, "truthMuon", msgLevel()));
    m_tree.addBranch(std::make_shared<MuonPRDTest::SegmentVariables>(m_tree, m_truthSegCont, "truthSegment", msgLevel()));
    m_tree.addBranch(std::make_shared<MDTCandidateTester>(m_tree, m_mdtCandidateKey));
    m_tree.addBranch(std::make_shared<MDTCandValInfoTester>(m_tree, m_candidateInfoKey));
    m_tree.addBranch(std::make_shared<RPCCandidateTester>(m_tree, m_rpcCandidateKey));
    m_tree.addBranch(std::make_shared<MuonValR4::MdtDriftCircleVariables>(m_tree, m_mdtPrdKey, msgLevel()));

    ATH_CHECK(m_tree.init(this));
    return StatusCode::SUCCESS;
  }

  StatusCode L1MDTValidation::execute(const EventContext& ctx) {
    ATH_MSG_DEBUG("Executing L1MDTValidation " << name() << "...");
    return m_tree.fill(ctx) ? StatusCode::SUCCESS : StatusCode::FAILURE;
  }
  StatusCode L1MDTValidation::finalize() {
    ATH_MSG_DEBUG("Finalizing " << name() << "...");
    ATH_CHECK(m_tree.write());
    return StatusCode::SUCCESS;
  }

} // namespace L1Muon
