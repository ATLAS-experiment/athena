/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef L1MDTValidation_MDTCANDIDATETESTER_H
#define L1MDTValidation_MDTCANDIDATETESTER_H


#include "xAODTrigL1Muon/L1MDTCandDataContainer.h"
#include "MuonTesterTree/MuonTesterTreeDict.h"
#include "StoreGate/ReadHandleKey.h"

namespace L1Muon {
    /**
     * @brief Writes L1 MDT candidate fields to a MuonTesterTree.
     */
    class MDTCandidateTester : public MuonVal::MuonTesterBranch {
        public:
            /**
             * @param tree Tree that owns the output branches
             * @param container_name StoreGate key of the L1 MDT candidate container
             */
            MDTCandidateTester(MuonVal::MuonTesterTree& tree, const std::string& container_name); //, MSG::Level msglvl);
            ~MDTCandidateTester() = default;

        /**
         * @brief Reads the L1 MDT candidates and fills their output branches
         * @return True if the container was read and its candidates were added;
         *         false if the required container is not available
         */
        bool fill(const EventContext& ctx) override final;

        bool declare_keys();
        bool init() override;  

        private:
            SG::ReadHandleKey<xAOD::L1MDTCandDataContainer> m_candKey{};
            MuonVal::VectorBranch<unsigned int>& m_MDT_cand_index{parent().newVector<unsigned int>("MDT_cand_index")};
            MuonVal::VectorBranch<uint8_t>& m_MDT_SLcand_pt{parent().newVector<uint8_t>("MDT_SLcand_pt")};
            MuonVal::VectorBranch<uint16_t>& m_MDT_SLcand_phi{parent().newVector<uint16_t>("MDT_SLcand_phi")};
            MuonVal::VectorBranch<uint16_t>& m_MDT_SLcand_eta{parent().newVector<uint16_t>("MDT_SLcand_eta")};
            MuonVal::VectorBranch<uint8_t>& m_MDT_SLcand_charge{parent().newVector<uint8_t>("MDT_SLcand_charge")};
            MuonVal::VectorBranch<uint8_t>& m_MDT_cand_charge{parent().newVector<uint8_t>("MDT_cand_charge")};
            MuonVal::VectorBranch<uint8_t>& m_MDT_cand_threshold{parent().newVector<uint8_t>("MDT_cand_threshold")};
            MuonVal::VectorBranch<uint16_t>& m_MDT_cand_bcTag{parent().newVector<uint16_t>("MDT_cand_bcTag")};
            MuonVal::VectorBranch<uint16_t>& m_MDT_cand_subdetectorId{parent().newVector<uint16_t>("MDT_cand_subdetectorId")};
            MuonVal::VectorBranch<uint8_t>& m_MDT_cand_mdtFlag{parent().newVector<uint8_t>("MDT_cand_mdtFlag")};
            MuonVal::VectorBranch<uint16_t>& m_MDT_cand_sectorId{parent().newVector<uint16_t>("MDT_cand_sectorId")};
            MuonVal::VectorBranch<uint8_t>&  m_MDT_cand_mdtPt{parent().newVector<uint8_t>("MDT_cand_mdtPt")};
            MuonVal::VectorBranch<uint16_t>& m_MDT_cand_mdtEta{parent().newVector<uint16_t>("MDT_cand_mdtEta")};
        };
}  // namespace L1Muon
#endif  // L1MDTValidation_MDTCANDIDATETESTER_H