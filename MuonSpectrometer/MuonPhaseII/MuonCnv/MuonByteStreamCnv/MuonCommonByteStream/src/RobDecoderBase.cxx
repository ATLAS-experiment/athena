/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonCommonByteStream/RobDecoderBase.h"

#include <algorithm>
#include <exception>
#include <format>

#include "eformat/eformat.h"

namespace MuonR4::bs {

  void RobDecoderBase::decode(const eformat::read::ROBFragment& rob) {
    reset();
    m_sourceId = rob.rob_source_id();
    try {
      rob.check();
    } catch (const std::exception& e) {
      addError(CommonError::RobCheckFailed, e.what());
      return;
    }
    decodeData(std::span<const uint32_t>{rob.rod_data(), rob.rod_ndata()});
  }

  void RobDecoderBase::decode(const std::span<const uint32_t> rodData) {
    reset();
    decodeData(rodData);
  }

  void RobDecoderBase::reset() {
    clear();
    m_sourceId = 0;
    m_decodedWords = 0;
    m_currentOffset = 0;
    m_errors.clear();
  }

  void RobDecoderBase::decodeData(const std::span<const uint32_t> rodData) {
    std::size_t offset = 0;
    bool stopped = false;

    while (rodData.size() - offset >= minPacketWords()) {
      const std::span<const uint32_t> remaining = rodData.subspan(offset);
      m_currentOffset = offset;

      try {
        const std::size_t used = decodePacket(remaining);
        if (used == 0) {
          // protection against infinite loops in derived decoders
          addError(CommonError::NoProgress, "Packet decoder consumed no words");
          stopped = true;
          break;
        }
        offset += std::min(used, remaining.size());
      } catch (const DecodeException& e) {
        addError(e.code(), e.what());
        std::size_t skip = e.wordsToSkip();
        if (skip == DecodeException::SkipPacket) {
          skip = FelixHeader::peekPacketWords(remaining, felixLengthUnit()).value_or(minPacketWords());
        }
        if (skip == DecodeException::StopDecoding) {
          stopped = true;
          break;
        }
        offset += std::min(skip, remaining.size());
      } catch (const std::exception& e) {
        addError(CommonError::Unknown, e.what());
        stopped = true;
        break;
      }
    }

    m_decodedWords = offset;
    if (!stopped && offset < rodData.size()) {
      m_currentOffset = offset;
      addError(CommonError::Incomplete, std::format("There are remaining words ({}) after decoding", rodData.size() - offset));
    }
  }

  void RobDecoderBase::addError(const std::error_code code, std::string message, const Severity severity) {
    m_errors.push_back(DecodeError{code, severity, m_currentOffset, std::move(message)});
  }

  bool RobDecoderBase::hasError() const {
    return std::any_of(m_errors.begin(), m_errors.end(), [](const DecodeError& e) { return e.severity == Severity::Error; });
  }

  bool RobDecoderBase::hasWarning() const {
    return std::any_of(m_errors.begin(), m_errors.end(), [](const DecodeError& e) { return e.severity == Severity::Warning; });
  }

}  // namespace MuonR4::bs
