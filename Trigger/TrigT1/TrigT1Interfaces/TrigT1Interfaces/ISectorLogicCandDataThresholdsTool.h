/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef TRIGT1INTERFACES_ISECTORLOGICCANDDATATHRESHOLDSTOOL_H
#define TRIGT1INTERFACES_ISECTORLOGICCANDDATATHRESHOLDSTOOL_H

// Athena/Gaudi include(s):
#include "GaudiKernel/IAlgTool.h"

// Trigger include(s):
#include "TrigConfData/L1Threshold.h"

// xAOD include(s):
#include "xAODTrigL1Muon/SectorLogicCandData.h"

// System include(s):
#include <cstdint>
#include <memory>
#include <vector>

namespace LVL1 {

  /**
   * @class ISectorLogicCandDataThresholdsTool
   * @brief Interface for tools evaluating which L1 muon thresholds a sector logic candidate passes
   */
  class ISectorLogicCandDataThresholdsTool : virtual public IAlgTool {

  public:

    DeclareInterfaceID(ISectorLogicCandDataThresholdsTool, 1, 0);

    using ThrVec = std::vector<std::shared_ptr<TrigConf::L1Threshold>>;

    /**
     * @brief Get the threshold decisions for a sector logic candidate
     * @param cand The sector logic candidate to evaluate
     * @param menuThresholds The muon thresholds of the L1 menu
     * @return Bit pattern with one bit per threshold (indexed by the threshold mapping), set if the threshold is passed
     */
    virtual uint64_t getPattern(const xAOD::SectorLogicCandData& cand,
                                const ThrVec& menuThresholds) const = 0;

  };

} // namespace LVL1

#endif // TRIGT1INTERFACES_ISECTORLOGICCANDDATATHRESHOLDSTOOL_H
