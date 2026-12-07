/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_VERSIONS_MMRDO_V1_H
#define XAODMUONRAWDATA_VERSIONS_MMRDO_V1_H

#include "xAODMuonRawData/versions/MuonRDO_v1.h"

namespace xAOD {

  /**
   * @brief Phase-II MicroMegas RDO: one VMM hit of a MM strip.
   *
   * Replaces Muon::MM_RawData. The values are always the VMM counts of the readout (the legacy
   * timeAndChargeInCounts()==false mode with times in ns / charges in electrons does not exist anymore):
   * the calibration to ns and charge is done in the RDO -> PRD conversion.
   *
   * Offline identification: identifierHash() (detector element = MM multilayer) + gasGap() + channel().
   * The online coordinates (elink, VMM, VMM channel) are not stored: they follow from the cabling.
   */
  class MmRDO_v1 : public MuonRDO_v1 {
   public:
    MmRDO_v1() = default;
    virtual ~MmRDO_v1() = default;

    TechnologyIndex technology() const override final { return TechnologyIndex::MM; }

    /// @brief Gas gap in the multilayer [1-4]
    std::uint8_t gasGap() const;
    void setGasGap(std::uint8_t gasGap);

    /// @brief Strip number in the gas gap (offline numbering, starting from 1)
    std::uint16_t channel() const;
    void setChannel(std::uint16_t channel);

    /// @brief Time (TDC counts, 8 bits)
    std::uint16_t tdo() const;
    void setTdo(std::uint16_t tdo);

    /// @brief Charge (ADC counts, 10 bits)
    std::uint16_t pdo() const;
    void setPdo(std::uint16_t pdo);

    /// @brief Bunch crossing of the hit relative to the L1A in the readout window [0-7]
    std::uint8_t relBcId() const;
    void setRelBcId(std::uint8_t relBcId);

    /// @brief The hit was read out by the neighbor logic of the VMM (technology flag 0)
    bool neighbor() const { return techFlag(s_neighborFlag); }
    void setNeighbor(bool on = true) { setTechFlag(s_neighborFlag, on); }

   private:
    static constexpr unsigned s_neighborFlag = 0;
  };

}  // namespace xAOD

#endif  // XAODMUONRAWDATA_VERSIONS_MMRDO_V1_H
