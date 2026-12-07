/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_VERSIONS_MUONRDO_V1_H
#define XAODMUONRAWDATA_VERSIONS_MUONRDO_V1_H

#include <cstdint>

#include "AthContainers/AuxElement.h"
#include "Identifier/IdentifierHash.h"
#include "MuonStationIndex/MuonStationIndex.h"

namespace xAOD {

  /**
   * @brief Common base class of the Phase-II muon RDOs.
   *
   * One object = one hit: a readout channel that fired, in one bunch crossing of the readout window
   * (e.g. one VMM hit word for the NSW). Channels without signal have no RDO; a channel that fired in
   * several bunch crossings has one RDO per hit. Same granularity as the legacy RDOs and the bytestream.
   *
   * The RDO holds what the readout sends, in counts, before any calibration. Common to all technologies:
   *  - identifierHash(): hash of the offline detector element (MuonIdHelper detector element hash, as
   *    the identifierHash() of the Phase-II PRDs); the channel inside the element is technology specific.
   *  - status(): quality flags of the hit. Bits 0-7 are common (Flag), bits 8-15 technology specific
   *    (defined by the derived classes through techFlag/setTechFlag).
   *  - technology(): the technology, from the concrete type (not stored).
   *
   * The RDO containers are sorted by identifierHash() (contract of every producer, see
   * xAODMuonRawData/MuonRawDataHelpers.h): per-chamber access with xAOD::ChamberViewer (xAODMuonViews):
   * next() for the sequential loop over the chambers, loadView(IdentifierHash) for random access.
   *
   * The ROB of a hit is not stored: it follows from the offline identifier through the cabling (and the
   * readout configuration), as the online coordinates of the channel. The per-ROB/per-event information
   * (ROB status words, event validity, ...) is not repeated per hit: it lives in xAOD::MuonRobHeader (an
   * xAOD container cannot hold persistent container-level fields). The hits of a ROB that is not valid
   * (MuonRobHeader::isValid() false) are flagged with Flag::BadRob by the decoding.
   */
  class MuonRDO_v1 : public SG::AuxElement {
   public:
    using TechnologyIndex = Muon::MuonStationIndex::TechnologyIndex;

    /// @brief Common quality flags (bits 0-7 of status())
    enum class Flag : std::uint16_t {
      ParityError = 1U << 0,    ///< the hit word failed the parity check
      DecodingError = 1U << 1,  ///< decoded from a packet with errors: the content may be unreliable
      Saturated = 1U << 2,      ///< at least one value at the maximum of its field (or clamped to it)
      Masked = 1U << 3,         ///< channel flagged as masked / dead
      BadRob = 1U << 4,         ///< the ROB of the hit is not valid (see its xAOD::MuonRobHeader flags)
    };
    /// flags making a hit not good (isGood())
    static constexpr std::uint16_t s_badFlags = static_cast<std::uint16_t>(Flag::ParityError) |
                                                static_cast<std::uint16_t>(Flag::DecodingError) |
                                                static_cast<std::uint16_t>(Flag::Masked) |
                                                static_cast<std::uint16_t>(Flag::BadRob);
    /// first bit of status() available to the technology specific flags
    static constexpr unsigned s_firstTechFlagBit = 8;
    /// number of technology specific flags
    static constexpr unsigned s_nTechFlags = 8;

    MuonRDO_v1() = default;
    virtual ~MuonRDO_v1() = default;

    /// @brief Technology of the RDO
    virtual TechnologyIndex technology() const = 0;

    /// @brief Hash of the offline detector element
    IdentifierHash identifierHash() const;
    void setIdentifierHash(IdentifierHash hash);

    /// @brief All the quality flags
    std::uint16_t status() const;
    void setStatus(std::uint16_t status);

    /// @brief Common flags
    bool hasFlag(Flag flag) const;
    void setFlag(Flag flag, bool on = true);

    /// @brief No parity/decoding error, not masked and from a valid ROB (Saturated hits are good)
    bool isGood() const;

   protected:
    /// @brief Technology specific flag number bit (0 <= bit < s_nTechFlags)
    bool techFlag(unsigned bit) const;
    void setTechFlag(unsigned bit, bool on);
  };

}  // namespace xAOD

#endif  // XAODMUONRAWDATA_VERSIONS_MUONRDO_V1_H
