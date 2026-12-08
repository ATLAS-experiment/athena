
/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MDTVALIDATION_L1MDTVALIDATION_H
#define L1MDTVALIDATION_L1MDTVALIDATION_H

#include <AthenaBaseComps/AthHistogramAlgorithm.h>
#include <MuonTesterTree/MuonTesterTree.h>

#include <string>

namespace L1Muon{

   /**
    * @brief Collects L1 MDT/RPC candidates (L1MDTCandData and L1RPCCandData),
    *       additional MDT information (CandidateInfo), truth information 
    *       (truth muons and segments) and drift-circle data for validation
    *
    * It registers the corresponding MuonTesterTree branches, fills
    * them for each event, and writes the tree
    */
   class L1MDTValidation : public AthHistogramAlgorithm{
      public:
        using AthHistogramAlgorithm::AthHistogramAlgorithm;
       
        ~L1MDTValidation() = default;

        /**
         * @brief Fills the validation tree for the current event
         * @return Success if all required branches were filled
         */
        StatusCode execute(const EventContext& ctx) override;
        StatusCode initialize() override;
        StatusCode finalize() override;

      private:
      /// StoreGate key of the L1 MDT candidate input
      Gaudi::Property<std::string> m_mdtCandidateKey{this, "MDTCandKey", "L1MDTCandData"};
      /// StoreGate key of the L1 RPC candidate input
      Gaudi::Property<std::string> m_rpcCandidateKey{this, "RPCCandKey", "L1RPCCandData"};
      /// StoreGate key of the optional transient MDT CandidateInfo input
      Gaudi::Property<std::string> m_candidateInfoKey{this, "CandidateInfoKey", "L1MDTCandidateInfo"};
      /// StoreGate key of the MDT drift-circle input
      Gaudi::Property<std::string> m_mdtPrdKey{this, "MdtPrdKey", "xMdtDriftCircles"};
      /// StoreGate key of the truth-particle input
      Gaudi::Property<std::string> m_truthMuonCont{this, "TruthMuons", "MuonTruthParticles"};
      /// StoreGate key of the truth-segment input
      Gaudi::Property<std::string> m_truthSegCont{this, "TruthSegments", "MuonTruthSegments"};

      /// The validation tree
      MuonVal::MuonTesterTree m_tree{"MuonL1Test", "MUONL1VALIDSTREAM"};
  };
} // namespace L1Muon

#endif // L1MDTVALIDATION_L1MDTVALIDATION_H
