/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MURoIThresholdsTool.h"
#include "utilities.h"
#include <memory>
using namespace HLTSeedingNs;

uint64_t MURoIThresholdsTool::getPattern(const EventContext& /*ctx*/,
                                         const xAOD::MuonRoI& roi,
                                         const RoIThresholdsTool::ThrVec& menuThresholds,
                                         const TrigConf::L1ThrExtraInfoBase& /*menuExtraInfo*/) const {
  uint32_t thr_num = static_cast<uint32_t>(roi.getThrNumber());

  uint64_t thresholdsPattern = 0;

  // Iterate through thresholds and see which ones are passed
  for (const std::shared_ptr<TrigConf::L1Threshold>& thrBase : menuThresholds) {
    TrigConf::L1Threshold_MU* thr = static_cast<TrigConf::L1Threshold_MU*>(thrBase.get());

    bool passed{false};

    // e.g. threshold number is simply required.
    if (thr_num >= thr->idxBarrel() || thr_num >= thr->idxEndcap() || thr_num >= thr->idxForward()) {
      passed = true;
    }

    if (passed) {
      // set the corresponding bit in the pattern
      thresholdsPattern |= (1_u64 << thr->mapping());
    }

  } // loop over thresholds

  return thresholdsPattern;
}

// Get the threshold decisions for a sector logic candidate
uint64_t MURoIThresholdsTool::getPattern(const xAOD::SectorLogicCandData& sectorLogicCand,
                                         const ThrVec& menuThresholds) const {

  uint64_t thresholdsPattern = 0;

  const uint32_t candThrIdx = sectorLogicCand.ptThresh();
  if (candThrIdx == 0) return thresholdsPattern;

  // TODO: Placeholder until the Phase-II muon threshold definitions are known
  // Only the pT threshold index is compared, and the rpcFlags and tgcFlags of the thresholds are ignored
  const bool isRPC = (sectorLogicCand.system() == xAOD::SectorLogicCandData::RPC);

  // Iterate through thresholds and see which ones are passed
  for (const std::shared_ptr<TrigConf::L1Threshold>& thrBase : menuThresholds) {
    const auto* thr = static_cast<const TrigConf::L1Threshold_MU*>(thrBase.get());

    // The threshold index of the system of the candidate is required
    const unsigned int thrIdx = isRPC ? thr->idxBarrel() : thr->idxEndcap();
    if (candThrIdx >= thrIdx) {
      thresholdsPattern |= (1_u64 << thr->mapping());
    }

  } // loop over thresholds

  return thresholdsPattern;
}
