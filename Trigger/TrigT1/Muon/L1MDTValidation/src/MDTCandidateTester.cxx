/*
Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#include "MDTCandidateTester.h"
#include "xAODTrigL1Muon/L1MDTCandData.h"
#include "xAODTrigL1Muon/L1MDTCandDataContainer.h"
#include <StoreGate/ReadHandle.h>

namespace L1Muon {
    MDTCandidateTester::MDTCandidateTester(MuonVal::MuonTesterTree& tree, const std::string& container_name) : //, MSG::Level msglvl) :
        MuonTesterBranch(tree, "L1MDT tester " + container_name), m_candKey{container_name} {}
 
    bool MDTCandidateTester::fill(const EventContext& ctx) {
        SG::ReadHandle<xAOD::L1MDTCandDataContainer> MdtCandidateContainer{m_candKey, ctx};
        if (!MdtCandidateContainer.isValid()) {
            ATH_MSG_FATAL("Failed to retrieve candidate container " << m_candKey.fullKey());
            return false;
        }
        ATH_MSG_DEBUG("retrieved MDT Candidate Container with size " << MdtCandidateContainer->size());

        if (MdtCandidateContainer->size() == 0) ATH_MSG_DEBUG(" MDT Candidate Container empty ");

        for (const xAOD::L1MDTCandData* cand : *MdtCandidateContainer) {
            m_MDT_cand_index.push_back(cand->index());
            m_MDT_SLcand_pt.push_back(cand->l1Pt()); // SL candidate pt/eta/phi 
            m_MDT_SLcand_phi.push_back(cand->l1Phi());
            m_MDT_SLcand_eta.push_back(cand->l1Eta());
            m_MDT_SLcand_charge.push_back(cand->l1SlCharge());
            m_MDT_cand_charge.push_back(cand->l1MdtCharge());
            m_MDT_cand_threshold.push_back(cand->l1Threshold());
            m_MDT_cand_subdetectorId.push_back(cand->l1SubdetectorId());
            m_MDT_cand_sectorId.push_back(cand->l1SectorId());
            m_MDT_cand_bcTag.push_back(cand->bcTag());
            m_MDT_cand_mdtFlag.push_back(cand->l1MdtFlag());
            m_MDT_cand_mdtPt.push_back(cand->l1MdtPt()); // MDT candidate pt/eta
            m_MDT_cand_mdtEta.push_back(cand->l1MdtEta());
        }
        return true;
    }
    bool MDTCandidateTester::declare_keys() { return declare_dependency(m_candKey); }
    bool MDTCandidateTester::init() {
        return declare_keys();
    }

}  // namespace L1Muon


