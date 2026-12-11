/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "L1MuonBarrelAlg.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "SectorLogicWordEncoder.h"
#include "StoreGate/ReadHandle.h"
#include "xAODMuonViews/FillContainer.h"

namespace L1Muon {
namespace {

constexpr int currentBcOffset = 0;
// Board and fiber identifiers remain unset until their conventions are defined.
constexpr std::uint16_t unsetBoardId = 0U;
constexpr std::uint16_t unsetFiberId = 0U;

}  // namespace

StatusCode L1MuonBarrelAlg::initialize() {
  ATH_CHECK(m_rpcInputKey.initialize());
  ATH_CHECK(m_mdtInputKey.initialize(!m_mdtInputKey.empty()));
  ATH_CHECK(m_outputKey.initialize());
  return StatusCode::SUCCESS;
}

StatusCode L1MuonBarrelAlg::execute(const EventContext& ctx) const {
  const xAOD::L1RPCCandDataContainer* rpcCandidates{};
  ATH_CHECK(SG::get(rpcCandidates, m_rpcInputKey, ctx));

  const xAOD::L1MDTCandDataContainer* mdtCandidates{};
  if (!m_mdtInputKey.empty()) {
    ATH_CHECK(SG::get(mdtCandidates, m_mdtInputKey, ctx));
  }

  xAOD::FillContainer<xAOD::SectorLogicCandDataContainer,
                      xAOD::SectorLogicCandDataAuxContainer>
      output{};

  // TODO: combine with MDT-TP candidates once they are available.
  for (const xAOD::L1RPCCandData* candidate : *rpcCandidates) {
    const L1RPC::SectorLogicWords words =
        L1RPC::SectorLogicWordEncoder::encode(*candidate);
    xAOD::SectorLogicCandData* outputCandidate =
        output->push_back(std::make_unique<xAOD::SectorLogicCandData>());
    outputCandidate->initialize(
        std::vector<std::uint32_t>{words.candWord, words.candExtraWord},
        currentBcOffset, unsetBoardId, unsetFiberId);
  }

  ATH_MSG_DEBUG("Received " << rpcCandidates->size() << " RPC and "
                            << (mdtCandidates ? mdtCandidates->size() : 0U)
                            << " MDT-TP candidates; wrote " << output->size()
                            << " Sector Logic candidates");

  ATH_CHECK(output.record(m_outputKey, ctx));
  return StatusCode::SUCCESS;
}

}  // namespace L1Muon
