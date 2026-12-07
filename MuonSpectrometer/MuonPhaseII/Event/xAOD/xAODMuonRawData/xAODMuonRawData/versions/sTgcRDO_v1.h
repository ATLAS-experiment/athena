/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_VERSIONS_STGCRDO_V1_H
#define XAODMUONRAWDATA_VERSIONS_STGCRDO_V1_H

#include "xAODMuonRawData/versions/MuonRDO_v1.h"

namespace xAOD {

  /**
   * @brief Phase-II sTGC RDO: one VMM hit of a sTGC pad, strip or wire group.
   *
   * Replaces Muon::STGC_RawData. As for the MM, the values are always the VMM counts (no time in ns,
   * no timeAndChargeInCounts()). The legacy isDead() is the common Flag::Masked; the legacy bcTag() is
   * relBcId().
   *
   * Offline identification: identifierHash() (detector element = sTGC multilayer) + gasGap() +
   * channelType() + channel(). The online coordinates are not stored: they follow from the cabling.
   */
  class sTgcRDO_v1 : public MuonRDO_v1 {
   public:
    /// @brief Channel types, same values as sTgcIdHelper::sTgcChannelTypes
    enum class ChannelType : std::uint8_t { Pad = 0, Strip = 1, Wire = 2 };

    sTgcRDO_v1() = default;
    virtual ~sTgcRDO_v1() = default;

    TechnologyIndex technology() const override final { return TechnologyIndex::STGC; }

    /// @brief Gas gap in the multilayer [1-4]
    std::uint8_t gasGap() const;
    void setGasGap(std::uint8_t gasGap);

    /// @brief Pad, strip or wire group
    ChannelType channelType() const;
    void setChannelType(ChannelType type);

    /// @brief Channel number in the gas gap (offline numbering of the channel type)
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

#endif  // XAODMUONRAWDATA_VERSIONS_STGCRDO_V1_H
