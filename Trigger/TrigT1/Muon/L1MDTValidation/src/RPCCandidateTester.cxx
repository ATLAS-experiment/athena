/*
Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "RPCCandidateTester.h"

#include "xAODTrigL1Muon/L1RPCCandData.h"
#include "xAODTrigL1Muon/L1RPCCandDataContainer.h"
#include <StoreGate/ReadHandle.h>

namespace L1Muon {
    RPCCandidateTester::RPCCandidateTester(MuonVal::MuonTesterTree& tree, const std::string& container_name) : //, MSG::Level msglvl) :
        MuonTesterBranch(tree, "L1RPC tester " + container_name), m_candKey{container_name} {}
 
    bool RPCCandidateTester::fill(const EventContext& ctx) {

        SG::ReadHandle<xAOD::L1RPCCandDataContainer> RpcCandidateContainer{m_candKey, ctx};
        if (!RpcCandidateContainer.isValid()) {
            ATH_MSG_FATAL("Failed to retrieve candidate container " << m_candKey.fullKey());
            return false;
        }
        ATH_MSG_DEBUG("retrieved RPC Candidate Container with size " << RpcCandidateContainer->size());

        if (RpcCandidateContainer->size() == 0) ATH_MSG_DEBUG(" RPC Candidate Container empty ");

        for (const xAOD::L1RPCCandData* cand : *RpcCandidateContainer) {
            m_RPC_cand_pt.push_back(cand->l1Pt());
            m_RPC_cand_phi.push_back(cand->l1Phi());
            m_RPC_cand_eta.push_back(cand->l1Eta());
            m_RPC_cand_charge.push_back(cand->l1CandCharge());
            m_RPC_cand_threshold.push_back(cand->l1Threshold());
            m_RPC_cand_bcTag.push_back(cand->bcTag());
            m_RPC_cand_subdetectorId.push_back(cand->l1SubdetectorId());
            m_RPC_cand_sectorId.push_back(cand->l1SectorId());
            m_RPC_cand_zPos1.push_back(cand->l1ZPos().at(0));
            m_RPC_cand_zPos2.push_back(cand->l1ZPos().at(1));
            m_RPC_cand_zPos3.push_back(cand->l1ZPos().at(2));
            m_RPC_cand_zPos4.push_back(cand->l1ZPos().at(3));
        }
        return true;
    }
    bool RPCCandidateTester::declare_keys() { return declare_dependency(m_candKey); }
    bool RPCCandidateTester::init() {
        return declare_keys();
    }
}  // namespace L1Muon


