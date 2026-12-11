/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef L1MUONBARREL_L1MUONBARRELALG_H
#define L1MUONBARREL_L1MUONBARRELALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "xAODTrigL1Muon/L1MDTCandDataContainer.h"
#include "xAODTrigL1Muon/L1RPCCandDataContainer.h"
#include "xAODTrigL1Muon/SectorLogicCandDataAuxContainer.h"
#include "xAODTrigL1Muon/SectorLogicCandDataContainer.h"

namespace L1Muon {

/**
 * @brief Second stage of the Run-4+ Barrel Sector Logic.
 *
 * The algorithm combines RPC and MDT-TP candidates into the RPC-side
 * SectorLogicCandData container sent towards MuCTPI. Candidate combination
 * and word encoding will be added in later merge requests.
 */
class L1MuonBarrelAlg final : public AthReentrantAlgorithm {
 public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

 private:
  SG::ReadHandleKey<xAOD::L1RPCCandDataContainer> m_rpcInputKey{
      this, "RPCInputKey", "L1RPCCandData", "RPC Sector Logic candidates"};

  // Optional until the MDT-TP candidate producer is available.
  SG::ReadHandleKey<xAOD::L1MDTCandDataContainer> m_mdtInputKey{
      this, "MDTInputKey", "", "MDT-TP candidates (optional)"};

  SG::WriteHandleKey<xAOD::SectorLogicCandDataContainer> m_outputKey{
      this, "OutputKey", "L1BarrelCandData",
      "RPC-side Sector Logic candidates sent towards MuCTPI"};
};

}  // namespace L1Muon

#endif  // L1MUONBARREL_L1MUONBARRELALG_H
