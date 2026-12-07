/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_VERSIONS_MUONROBHEADER_V1_H
#define XAODMUONRAWDATA_VERSIONS_MUONROBHEADER_V1_H

#include <cstdint>

#include "AthContainers/AuxElement.h"
#include "MuonStationIndex/MuonStationIndex.h"

namespace xAOD {

  /**
   * @brief Per-ROB information of the Phase-II muon readout: one object per ROB of the event.
   *
   * Holds what is common to all the RDOs of a ROB and is not repeated in every RDO: the source
   * identifier, the event identification of the ROD header (L1ID, BCID), the ROB/ROD status words and
   * the outcome of the decoding (flags(), isValid()). The RDOs do not store their ROB (it follows from
   * the cabling): the decoding flags the RDOs of a ROB that is not valid (xAOD::MuonRDO_v1::Flag::BadRob).
   * The containers are sorted by sourceId() (contract of every producer): xAOD::findRobHeader() in
   * xAODMuonRawData/MuonRawDataHelpers.h.
   *
   * Filled by the bytestream decoding (RAW -> RDO). In the simulation (digit -> RDO) it is the ROB
   * layout the RDOs would be encoded into, with zero status words.
   *
   * flags(): bits 0-15 common (Flag), bits 16-31 technology specific (techFlag/setTechFlag).
   */
  class MuonRobHeader_v1 : public SG::AuxElement {
   public:
    using TechnologyIndex = Muon::MuonStationIndex::TechnologyIndex;

    /// @brief Common ROB flags (bits 0-15 of flags())
    enum class Flag : std::uint32_t {
      Missing = 1U << 0,        ///< ROB expected from the readout configuration but not in the event
      BadRobStatus = 1U << 1,   ///< non-zero ROB status word or failed fragment check
      BadRodStatus = 1U << 2,   ///< non-zero ROD status word
      L1IdMismatch = 1U << 3,   ///< ROD L1ID different from the event L1ID
      BcIdMismatch = 1U << 4,   ///< ROD BCID different from the event BCID
      Truncated = 1U << 5,      ///< ROD data shorter than expected / incomplete packets
      DecodingError = 1U << 6,  ///< at least one error decoding the ROD data (the RDOs of the bad packets are flagged too)
      ChecksumError = 1U << 7,  ///< at least one packet with a wrong checksum
    };
    static constexpr unsigned s_firstTechFlagBit = 16;
    static constexpr unsigned s_nTechFlags = 16;

    MuonRobHeader_v1() = default;
    virtual ~MuonRobHeader_v1() = default;

    /// @brief Source identifier of the ROB
    std::uint32_t sourceId() const;
    void setSourceId(std::uint32_t sourceId);

    /// @brief Technology of the ROB
    TechnologyIndex technology() const;
    void setTechnology(TechnologyIndex technology);

    /// @brief Extended L1ID of the ROD header
    std::uint32_t l1Id() const;
    void setL1Id(std::uint32_t l1Id);

    /// @brief BCID of the ROD header
    std::uint16_t bcId() const;
    void setBcId(std::uint16_t bcId);

    /// @brief First status word of the ROB header
    std::uint32_t robStatus() const;
    void setRobStatus(std::uint32_t status);

    /// @brief First status word of the ROD
    std::uint32_t rodStatus() const;
    void setRodStatus(std::uint32_t status);

    /// @brief Number of RDOs decoded from (or encoded into) the ROB
    std::uint32_t nRDOs() const;
    void setNRDOs(std::uint32_t n);

    /// @brief All the flags
    std::uint32_t flags() const;
    void setFlags(std::uint32_t flags);

    bool hasFlag(Flag flag) const;
    void setFlag(Flag flag, bool on = true);

    /// @brief Technology specific flag number bit (0 <= bit < s_nTechFlags)
    bool techFlag(unsigned bit) const;
    void setTechFlag(unsigned bit, bool on);

    /// @brief The ROB was read and decoded without any problem: no flag set
    bool isValid() const { return flags() == 0; }
  };

}  // namespace xAOD

#endif  // XAODMUONRAWDATA_VERSIONS_MUONROBHEADER_V1_H
