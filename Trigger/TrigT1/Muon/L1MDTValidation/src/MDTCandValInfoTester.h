/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef L1MDTValidation_MDT_CandValInfoTester_H
#define L1MDTValidation_MDT_CandValInfoTester_H

#include "L1MuonMDTTools/CandidateInfo.h"
#include "MuonTesterTree/MuonTesterTreeDict.h"
#include "StoreGate/ReadHandleKey.h"
namespace L1Muon {
    /**
     * @brief Writes L1MDT candidate validation object information (per-seed) to a MuonTesterTree
     *
     */
    class MDTCandValInfoTester : public MuonVal::MuonTesterBranch {
        public:
            /**
             * @param tree Tree that owns the output branches
             * @param container_name StoreGate key of the optional CandidateInfo container
             */
            MDTCandValInfoTester(MuonVal::MuonTesterTree& tree, const std::string& container_name); //, MSG::Level msglvl);
            ~MDTCandValInfoTester() = default;

        /**
         * @brief Adds the available CandidateInfo data to the tree
         * @return True if the data was written or the optional input was unavailable (since it is optional)
         */
        bool fill(const EventContext& ctx) override final;

        bool declare_keys();
        bool init() override;  

        private:
            /// Optional input container; an empty key disables detailed validation.
            SG::ReadHandleKey<L1Muon::L1MDT::CandidateInfoContainer> m_candidateInfoKey{};

            //RPC seed info and RPC hits line fit info
            MuonVal::VectorBranch<unsigned int>& m_candidateIndex{parent().newVector<unsigned int>("MDT_info_candidateIndex")};
            MuonVal::VectorBranch<unsigned int>& m_seedIndex{parent().newVector<unsigned int>("MDT_info_seedIndex")};
            MuonVal::VectorBranch<float>& m_eta{parent().newVector<float>("MDT_info_eta")};
            MuonVal::VectorBranch<float>& m_phi{parent().newVector<float>("MDT_info_phi")};
            MuonVal::VectorBranch<float>& m_rpcFitM{parent().newVector<float>("MDT_info_m")};
            MuonVal::VectorBranch<float>& m_rpcFitB{parent().newVector<float>("MDT_info_b")};
            MuonVal::VectorBranch<int>& m_heHalfWidth{parent().newVector<int>("MDT_info_heHalfWidth")};
            MuonVal::VectorBranch<bool>& m_processed{parent().newVector<bool>("MDT_info_processed")};
            MuonVal::VectorBranch<unsigned int>& m_rpcLayerCandidateIndex{parent().newVector<unsigned int>("MDT_info_rpcLayer_candidateIndex")};
            MuonVal::VectorBranch<unsigned int>& m_rpcLayerIndex{parent().newVector<unsigned int>("MDT_info_rpcLayer_index")};
            MuonVal::VectorBranch<float>& m_rpcZ{parent().newVector<float>("MDT_info_rpcZ")};
            MuonVal::VectorBranch<float>& m_rpcR{parent().newVector<float>("MDT_info_rpcR")};
            
            // chambers selected by the regions selectors
            MuonVal::VectorBranch<unsigned int>& m_regSelCandidateIndex{parent().newVector<unsigned int>("MDT_info_regSel_candidateIndex")};
            MuonVal::VectorBranch<unsigned long long>& m_regSelChamber{parent().newVector<unsigned long long>("MDT_info_regSel_chamber")};
            // chambers selected by the window around the RPC fit
            MuonVal::VectorBranch<unsigned int>& m_stationChamberCandidateIndex{parent().newVector<unsigned int>("MDT_info_stationChamber_candidateIndex")};
            MuonVal::VectorBranch<unsigned int>& m_stationChamberSlot{parent().newVector<unsigned int>("MDT_info_stationChamber_slot")};
            MuonVal::VectorBranch<unsigned long long>& m_stationChamber{parent().newVector<unsigned long long>("MDT_info_stationChamber_id")};
            
            // hit extraction validation info
            MuonVal::VectorBranch<unsigned int>& m_hitCandidateIndex{parent().newVector<unsigned int>("MDT_info_hit_candidateIndex")};
            MuonVal::VectorBranch<unsigned int>& m_hitStationSlot{parent().newVector<unsigned int>("MDT_info_hit_stationSlot")};
            MuonVal::VectorBranch<unsigned long long>& m_hitIdentifier{parent().newVector<unsigned long long>("MDT_info_hit_identifier")};

            //segment fitter validation info
            MuonVal::VectorBranch<unsigned int>& m_segmentCandidateIndex{parent().newVector<unsigned int>("MDT_info_segment_candidateIndex")};
            MuonVal::VectorBranch<unsigned int>& m_segmentStationSlot{parent().newVector<unsigned int>("MDT_info_segment_stationSlot")};
            MuonVal::VectorBranch<unsigned int>& m_segmentFinder{parent().newVector<unsigned int>("MDT_info_segment_finder")};
            MuonVal::VectorBranch<unsigned int>& m_segmentIndex{parent().newVector<unsigned int>("MDT_info_segment_index")};
            MuonVal::VectorBranch<float>& m_segmentM{parent().newVector<float>("MDT_info_segment_m")};
            MuonVal::VectorBranch<float>& m_segmentB{parent().newVector<float>("MDT_info_segment_b")};
            MuonVal::VectorBranch<float>& m_segmentChi2{parent().newVector<float>("MDT_info_segment_chi2")};
            MuonVal::VectorBranch<unsigned int>& m_segmentNHits{parent().newVector<unsigned int>("MDT_info_segment_nHits")};
            MuonVal::VectorBranch<float>& m_segmentZMin{parent().newVector<float>("MDT_info_segment_zMin")};
            MuonVal::VectorBranch<float>& m_segmentZMax{parent().newVector<float>("MDT_info_segment_zMax")};
            MuonVal::VectorBranch<float>& m_segmentZRef{parent().newVector<float>("MDT_info_segment_zRef")};
            MuonVal::VectorBranch<float>& m_segmentRRef{parent().newVector<float>("MDT_info_segment_rRef")};

            //pt estimation validation info
            MuonVal::VectorBranch<unsigned int>& m_ptCandidateIndex{parent().newVector<unsigned int>("MDT_info_pt_candidateIndex")};
            MuonVal::VectorBranch<unsigned int>& m_ptNStations{parent().newVector<unsigned int>("MDT_info_pt_nStations")};
            MuonVal::VectorBranch<float>& m_pt{parent().newVector<float>("MDT_info_pt")};
            MuonVal::VectorBranch<float>& m_ptDeltaBeta{parent().newVector<float>("MDT_info_pt_deltaBeta")};
            MuonVal::VectorBranch<float>& m_ptSagitta{parent().newVector<float>("MDT_info_pt_sagitta")};
            MuonVal::VectorBranch<float>& m_ptLeverArm{parent().newVector<float>("MDT_info_pt_leverArm")};
            MuonVal::VectorBranch<unsigned int>& m_ptAvailabilityCandidateIndex{parent().newVector<unsigned int>("MDT_info_ptAvailability_candidateIndex")};
            MuonVal::VectorBranch<bool>& m_ptAvailable{parent().newVector<bool>("MDT_info_ptAvailable")};

        };
}  // namespace L1Muon
#endif  // L1MDTValidation_MDT_CandValInfoTester_H

