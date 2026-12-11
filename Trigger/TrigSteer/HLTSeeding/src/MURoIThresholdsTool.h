/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef HLTSEEDING_MUROITHRESHOLDSTOOL_H
#define HLTSEEDING_MUROITHRESHOLDSTOOL_H

#include "HLTSeedingRoIToolDefs.h"
#include "HLTSeeding/IRoIThresholdsTool.h"
#include "xAODTrigger/MuonRoI.h"
#include "xAODTrigL1Muon/SectorLogicCandData.h"
#include "TrigT1Interfaces/ISectorLogicCandDataThresholdsTool.h"

/**
* @class MURoIThresholdsTool
* @brief Tool to evaluate which L1 muon thresholds a MuonRoI or a Phase-II sector logic candidate passes
*/
class MURoIThresholdsTool : public extends<HLTSeedingRoIToolDefs::Muon::ThresholdBaseClass,
                                           LVL1::ISectorLogicCandDataThresholdsTool> {

 public:
  MURoIThresholdsTool(const std::string& type, const std::string& name, const IInterface* parent)
  : base_class(type, name, parent) {}

  // Both base classes define ThrVec as the same type, so one has to be selected explicitly
  using ThrVec = HLTSeedingRoIToolDefs::Muon::ThresholdBaseClass::ThrVec;

  /** @brief Get the threshold decisions for a MuonRoI
   * @param ctx The event context
   * @param roi The MuonRoI to evaluate
   * @param menuThresholds The muon thresholds of the L1 menu
   * @param menuExtraInfo Extra information about the L1 thresholds
   * @return Bit pattern with one bit per threshold (indexed by the threshold mapping), set if the threshold is passed
   */
  virtual uint64_t getPattern(const EventContext& ctx,
                              const xAOD::MuonRoI& roi,
                              const ThrVec& menuThresholds,
                              const TrigConf::L1ThrExtraInfoBase& menuExtraInfo) const override;

  /**
   * @brief Get the threshold decisions for a Phase-II sector logic candidate (SectorLogicCandData)
   * @param sectorLogicCand The sector logic candidate to evaluate
   * @param menuThresholds The muon thresholds of the L1 menu
   * @return Bit pattern with one bit per threshold (indexed by the threshold mapping), set if the threshold is passed
   */
  virtual uint64_t getPattern(const xAOD::SectorLogicCandData& sectorLogicCand,
                              const ThrVec& menuThresholds) const override;
};

#endif // HLTSEEDING_MUROITHRESHOLDSTOOL_H
