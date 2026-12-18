/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_ROBENCODERBASE_H
#define MUONCOMMONBYTESTREAM_ROBENCODERBASE_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "MuonCommonByteStream/BitWriter.h"
#include "MuonCommonByteStream/FelixHeader.h"

namespace MuonR4::bs {

  /**
   * @brief Common base for the encoders of the ROD data of a ROB fragment (mirror of RobDecoderBase)
   *
   * The derived encoder holds the input of the current event, set through its own interface
   * (e.g. the hits of every elink, from the RDO content), and implements encodePackets():
   * it builds the payload of each elink packet with a BitWriter and adds it with addPacket(),
   * which writes the FELIX header in front of it.
   *
   * Only the ROD data words are produced. The ROB/ROD headers (run number, L1ID, BCID,
   * trigger type, status words) are added by the event assembler: the Athena
   * FullEventAssembler, or makeRobFragment() (RobFragmentBuilder.h) for standalone use and tests.
   *
   * Every ROD expected by the cabling must be encoded, also without data (empty ROB), e.g. in Athena:
   * @code
   *   for (const uint32_t rodId : rodIdsFromCabling) encoder.encode(rodId, *fea->getRodData(rodId));
   * @endcode
   *
   * Encoding errors (input not representable in the data format) are programming or input
   * errors: they throw std::invalid_argument / std::logic_error. Recoverable anomalies of the
   * input (e.g. a value clamped to its field size, a hit that cannot be encoded and is dropped)
   * are recorded as warnings, to be reported by the caller (e.g. ATH_MSG_WARNING in Athena):
   * the encoder has no logging on its own.
   */
  class RobEncoderBase {
   public:
    RobEncoderBase() = default;
    virtual ~RobEncoderBase() = default;
    RobEncoderBase(const RobEncoderBase&) = delete;
    RobEncoderBase& operator=(const RobEncoderBase&) = delete;

    /// @brief Append the ROD data of ROD @p rodSourceId to @p rodData
    /// @return number of words appended (0 for an empty ROD)
    std::size_t encode(uint32_t rodSourceId, std::vector<uint32_t>& rodData);

    /// @brief Encode all the given RODs, also the ones without data
    std::map<uint32_t, std::vector<uint32_t>> encode(std::span<const uint32_t> rodSourceIds);

    /// @brief A recoverable anomaly of the input, found while adding or encoding it
    struct EncodeWarning {
      std::error_code code;
      std::string message;
    };

    /// @brief Forget the input and the warnings of the current event
    void clear() {
      m_warnings.clear();
      clearInput();
    }

    /// @brief Warnings recorded since the last clear()
    const std::vector<EncodeWarning>& warnings() const { return m_warnings; }

   protected:
    /// forget the input of the current event (called by clear())
    virtual void clearInput() = 0;

    /// record a warning (see warnings())
    void addWarning(std::error_code code, std::string message) { m_warnings.push_back({code, std::move(message)}); }

    /// unit of the FELIX length field for this data stream
    virtual LengthUnit felixLengthUnit() const = 0;

    /// add the packets of ROD @p rodSourceId with addPacket(), in the order of the readout
    virtual void encodePackets(uint32_t rodSourceId) = 0;

    /// @brief Add one elink packet (FELIX header + payload) to the ROD being encoded
    /// @param payload packet payload; position() must be a whole number of bytes (LengthUnit::Bytes)
    ///        or of 32-bit words (LengthUnit::Words). The last word is zero-padded, as done by the swROD.
    /// @param felixStatus FELIX status (non-zero only to emulate FELIX errors)
    /// @throws std::logic_error if called outside encodePackets()
    void addPacket(uint32_t elinkWord, const BitWriter& payload, uint16_t felixStatus = 0);

   private:
    std::vector<uint32_t>* m_rodData{nullptr};  ///< ROD data being written, only during encode()
    std::vector<EncodeWarning> m_warnings;
  };

}  // namespace MuonR4::bs

#endif  // MUONCOMMONBYTESTREAM_ROBENCODERBASE_H
