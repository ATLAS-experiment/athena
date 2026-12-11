/*
    Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef WTAConeParallelHelper_h
#define WTAConeParallelHelper_h



#include "./WTAObject.h" // Use the WTAObject
#include "./WTAConeMaker.h" // The base class
#include <vector>
#include <memory>

struct WTAParallelConfig {
    // Configure parallel blocks
    // Take default values from WTASimTypes
    eta_t m_ETA_MIN = ETA_MIN;
    eta_t m_ETA_MAX = ETA_MAX;
    tech_t m_ETA_LEN = ETA_LEN;
    phi_t m_PHI_MIN = PHI_MIN;
    phi_t m_PHI_MAX = PHI_MAX;
    phi_t m_PHI_LEN = PHI_LEN;
    tech_t m_CORE_DIST = CORE_DIST;
};

class WTAConeParallelHelper{
    public:
        WTAConeParallelHelper(unsigned int block_n = 1):
          m_BlockN(block_n), m_DivideByEta(false), m_JetN(10), m_StoreAmbiguousJets(true)
        {}; // Constructor
        ~WTAConeParallelHelper () {}; // Destructor
        
        void SetBlockN(unsigned int block_n); // Call SetBlockN in the constructor
        void SetDivideByEta(bool divide_by_eta){m_DivideByEta = divide_by_eta;}
        void SetJetN(unsigned int jet_n){m_JetN = jet_n;}
        void SetStoreAmbiguousJets(bool store_ambiguous_jets){m_StoreAmbiguousJets = store_ambiguous_jets;}
        /// StoreAmbiguousJets
        // When merging the final four phi-blocks, the FW and cpp implementations differ
        // In FW, the phi-blocks come in according to their latency
        // In cpp, the phi-blocks come in fixed order of 0-1-2-3
        // There can be cases when two or more jets with same pt_t are created,
        // their ordering or some jet may get discarded due to the final truncation
        // If m_StoreAmbiguousJets is set true, it tracks all jets with same pt_t
        // and extend the length of final jet list(m_JetN)
        // Storing all possible jets that can be found in the FW implementation
        // This is a temporary solution(jae.jin.hong@cern.ch)

        void SetParallelConfig(const WTAParallelConfig& my_config){m_WTAParallelConfig = my_config;}
        const WTAParallelConfig& GetParallelConfig() {return m_WTAParallelConfig;}

        template<typename T>
        T PhiWrap(T phi);
        template<typename T>
        bool CheckInsideRegionPhi(T tower_pos, unsigned int iBlock, bool doWithOverlap = false);
        template<typename T>
        bool CheckInsideRegionEta(T tower_pos, unsigned int iBlock, bool doWithOverlap = false);
        void CreateBlocks(const std::vector<WTATrigObj>& all_towers);
        unsigned int GetBlockN(){return m_BlockN;};
        unsigned int GetJetN(){return m_JetN;};
        bool GetStoreAmbiguousJets(){return m_StoreAmbiguousJets;};

        template<typename WTAClassType>
        void RunParallelWTA(std::unique_ptr<WTAClassType>& AnyWTAClass); // Run this N times, without argument
        void CheckJetInCore();
        std::vector<WTAJet> GetAllJets();

        std::vector<WTATrigObj> GetStage1ConstituentListPerBlock(unsigned int iBlock) const {
            return m_stage1_constituentListPerBlock.at(iBlock);
        }
        std::vector<WTATrigObj> GetStage1SeedSortingPerBlock(unsigned int iBlock) const {
            return m_stage1_seedSortingListPerBlock.at(iBlock);
        }
        std::vector<WTAJet> GetStage2ConeSeedsPPerBlock(unsigned int iBlock) const {
            return m_stage2_coneSeedsPerBlock.at(iBlock);
        }
        std::vector<WTAJet> GetStage3ConeJetsPerBlock(unsigned int iBlock) const {
            return m_stage3_coneJetsPerBlock.at(iBlock);
        }

    private:
        unsigned int m_BlockN;
        bool m_DivideByEta;

        // Merge all BlockN jets > OverlapRemoval > final JetN truncation
        unsigned int m_JetN;
        bool m_StoreAmbiguousJets;

        std::vector<std::vector<WTATrigObj>> m_InputTowersPerBlock;
        std::vector<std::vector<WTAJet>> m_OutputJetsPerBlock;

        // For debugging
        std::vector<std::vector<WTATrigObj>> m_stage1_constituentListPerBlock;
        std::vector<std::vector<WTATrigObj>> m_stage1_seedSortingListPerBlock;
        std::vector<std::vector<WTAJet>> m_stage2_coneSeedsPerBlock;
        std::vector<std::vector<WTAJet>> m_stage3_coneJetsPerBlock;

        // Run-time parallel block configuration
        WTAParallelConfig m_WTAParallelConfig;
};

template<typename T>
bool WTAConeParallelHelper::CheckInsideRegionEta(T tower_pos, unsigned int iBlock, bool doWithOverlap) {
    T block_half_width = m_WTAParallelConfig.m_ETA_LEN / T(m_BlockN *2);
    T block_center = m_WTAParallelConfig.m_ETA_MIN + m_WTAParallelConfig.m_ETA_LEN / T(m_BlockN) * iBlock + block_half_width;
    if (doWithOverlap) {
        block_half_width = block_half_width + T(m_WTAParallelConfig.m_CORE_DIST);
    }
    // Compute min and max with potential wrap-around
    T block_min = block_center - block_half_width;
    T block_max = block_center + block_half_width;
    // Check inclusion
    return (tower_pos >= block_min) && (tower_pos < block_max);
}

template<typename T>
bool WTAConeParallelHelper::CheckInsideRegionPhi(T tower_pos, unsigned int iBlock, bool doWithOverlap) {
    T block_center = m_WTAParallelConfig.m_PHI_MIN + m_WTAParallelConfig.m_PHI_LEN / T(m_BlockN) * iBlock;
    T block_half_width = m_WTAParallelConfig.m_PHI_LEN / T(m_BlockN *2);
    if (doWithOverlap) {
        block_half_width = block_half_width + T(m_WTAParallelConfig.m_CORE_DIST);
    }

    // Compute min and max with potential wrap-around
    T block_min = PhiWrap(block_center - block_half_width);
    T block_max = PhiWrap(block_center + block_half_width);
    tower_pos = PhiWrap(tower_pos);
    // Check inclusion using modular range
    if (block_min < block_max) {
        return (tower_pos >= block_min) && (tower_pos < block_max);
    } else {
        // The Region wraps around (e.g., from +3.2 to -3.2)
        return (tower_pos >= block_min) || (tower_pos < block_max);
    }
}

// Include inline functions
#include "WTAConeParallelHelper.icc"
#endif