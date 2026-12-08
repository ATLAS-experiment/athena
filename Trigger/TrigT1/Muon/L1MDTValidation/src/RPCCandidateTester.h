/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef L1MDTValidation_RPCCANDIDATETESTER_H
#define L1MDTValidation_RPCCANDIDATETESTER_H

#include "xAODTrigL1Muon/L1RPCCandDataContainer.h"
#include "MuonTesterTree/MuonTesterTreeDict.h"
#include "StoreGate/ReadHandleKey.h"

namespace L1Muon {
    /**
     * @brief Writes L1 RPC candidate fields to a MuonTesterTree
     */
    class RPCCandidateTester : public MuonVal::MuonTesterBranch {
        public:
            /**
             * @param tree Tree that owns the output branches
             * @param container_name StoreGate key of the L1 RPC candidate container
             */
            RPCCandidateTester(MuonVal::MuonTesterTree& tree, const std::string& container_name);
            ~RPCCandidateTester() = default;

        /**
         * @brief Reads the L1 RPC candidates and fills their output branches
         * @return True if the container was read and its candidates were added;
         *         false if the container is not available
         */
        bool fill(const EventContext& ctx) override final;

        bool declare_keys();
        bool init() override;  

        private:
            SG::ReadHandleKey<xAOD::L1RPCCandDataContainer> m_candKey{};
            MuonVal::VectorBranch<uint8_t>& m_RPC_cand_pt{parent().newVector<uint8_t>("RPC_cand_pt")};
            MuonVal::VectorBranch<uint8_t>& m_RPC_cand_charge{parent().newVector<uint8_t>("RPC_cand_charge")};
            MuonVal::VectorBranch<uint16_t>& m_RPC_cand_phi{parent().newVector<uint16_t>("RPC_cand_phi")};
            MuonVal::VectorBranch<uint16_t>& m_RPC_cand_eta{parent().newVector<uint16_t>("RPC_cand_eta")};
            MuonVal::VectorBranch<uint8_t>& m_RPC_cand_threshold{parent().newVector<uint8_t>("RPC_cand_threshold")};
            MuonVal::VectorBranch<uint16_t>& m_RPC_cand_bcTag{parent().newVector<uint16_t>("RPC_cand_bcTag")};
            MuonVal::VectorBranch<uint16_t>& m_RPC_cand_subdetectorId{parent().newVector<uint16_t>("RPC_cand_subdetectorId")};
            MuonVal::VectorBranch<uint16_t>& m_RPC_cand_sectorId{parent().newVector<uint16_t>("RPC_cand_sectorId")};
            MuonVal::VectorBranch<uint16_t>& m_RPC_cand_zPos1{parent().newVector<uint16_t>("RPC_cand_zPos1")};
            MuonVal::VectorBranch<uint16_t>& m_RPC_cand_zPos2{parent().newVector<uint16_t>("RPC_cand_zPos2")};
            MuonVal::VectorBranch<uint16_t>& m_RPC_cand_zPos3{parent().newVector<uint16_t>("RPC_cand_zPos3")};
            MuonVal::VectorBranch<uint16_t>& m_RPC_cand_zPos4{parent().newVector<uint16_t>("RPC_cand_zPos4")};
        };
}  // namespace L1Muon
#endif  // L1MDTValidation_RPCCANDIDATETESTER_H


