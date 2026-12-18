/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_ROBDECODERBASE_H
#define MUONCOMMONBYTESTREAM_ROBDECODERBASE_H

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <system_error>
#include <vector>

#include "eformat/eformat.h"

#include "MuonCommonByteStream/DecodeError.h"
#include "MuonCommonByteStream/FelixHeader.h"

namespace MuonR4::bs {

  /**
   * @brief Common base for the decoders of a ROB fragment made of consecutive packets
   *
   * The base class owns the loop over the ROD data: the derived class decodes one
   * packet at a time (decodePacket) and returns the number of words it consumed.
   * Errors are handled uniformly:
   *  - DecodeException: the error is recorded and the loop recovers according to
   *    DecodeException::wordsToSkip() (stop, skip the FELIX packet, skip N words)
   *  - any other std::exception: recorded as CommonError::Unknown, decoding stops
   *  - words left at the end of a loop that was not stopped: CommonError::Incomplete
   * Error codes are std::error_code: CommonError for the common part, one enum per system.
   *
   * Decoders are reusable: each call to decode() resets the previous content.
   */
  class RobDecoderBase {
   public:
    RobDecoderBase() = default;
    virtual ~RobDecoderBase() = default;

    /// @brief Check and decode a ROB fragment
    void decode(const eformat::read::ROBFragment& rob);
    /// @brief Decode the ROD data words directly (e.g. for unit tests)
    void decode(std::span<const uint32_t> rodData);

    /// true if any error (not warning) was recorded
    bool hasError() const;
    /// true if any warning was recorded
    bool hasWarning() const;
    const std::vector<DecodeError>& errors() const { return m_errors; }

    /// ROB source id (0 if decoded from a plain span)
    uint32_t sourceId() const { return m_sourceId; }
    /// number of ROD data words processed in the last decode() call
    std::size_t decodedWords() const { return m_decodedWords; }

   protected:
    /// minimum number of words for a packet: the loop stops when fewer words are left
    virtual std::size_t minPacketWords() const = 0;
    /// unit of the FELIX header length, used to skip a packet after an error
    virtual LengthUnit felixLengthUnit() const = 0;
    /// decode one packet at the beginning of @p data; return the words consumed (> 0)
    virtual std::size_t decodePacket(std::span<const uint32_t> data) = 0;
    /// reset the system-specific content
    virtual void clear() = 0;

    /// record an error/warning for the packet currently being decoded
    void addError(std::error_code code, std::string message, Severity severity = Severity::Error);

   private:
    void reset();
    void decodeData(std::span<const uint32_t> rodData);

    uint32_t m_sourceId{0};
    std::size_t m_decodedWords{0};
    std::size_t m_currentOffset{0};
    std::vector<DecodeError> m_errors;
  };

}  // namespace MuonR4::bs

#endif  // MUONCOMMONBYTESTREAM_ROBDECODERBASE_H
