/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMMONBYTESTREAM_DECODEERROR_H
#define MUONCOMMONBYTESTREAM_DECODEERROR_H

/**
 * @file DecodeError.h
 * @brief Error handling shared by all the muon bytestream decoders (std-only)
 *
 * Errors are std::error_code values: the common part defines CommonError, and every
 * system defines its own enum (e.g. MuonR4::bs::nsw::NSWError) in its own package.
 * To declare a system enum:
 * @code
 *   namespace MuonR4::bs::mdt {
 *     enum class MDTError : int { SomeError = 1, ... };          // 0 is reserved for "no error"
 *     constexpr std::string_view toString(MDTError e);            // message of each code
 *     constexpr const char* errorCategoryName(MDTError) { return "MuonMDT"; }
 *     inline std::error_code make_error_code(MDTError e) { return makeErrorCode(e); }
 *   }
 *   template <> struct std::is_error_code_enum<MuonR4::bs::mdt::MDTError> : std::true_type {};
 * @endcode
 * After that, enum values convert implicitly to std::error_code and can be compared
 * directly with it (e.g. `error.code == mdt::MDTError::SomeError`).
 */

#include <cstddef>
#include <exception>
#include <limits>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

namespace MuonR4::bs {

  /// @brief Generic error category for a decoder error enum.
  /// Needs `toString(Enum)` and `errorCategoryName(Enum)` to be found by ADL.
  template <typename Enum>
  class ErrorCategory final : public std::error_category {
   public:
    const char* name() const noexcept override { return errorCategoryName(Enum{}); }
    std::string message(const int code) const override { return std::string(toString(static_cast<Enum>(code))); }
    static const ErrorCategory& instance() {
      static const ErrorCategory category;
      return category;
    }
  };

  /// @brief Build a std::error_code from a decoder error enum
  template <typename Enum>
  std::error_code makeErrorCode(const Enum e) {
    return {static_cast<int>(e), ErrorCategory<Enum>::instance()};
  }

  /// @brief Errors that can happen in any system
  enum class CommonError : int {
    Unknown = 1,         ///< generic std::exception caught
    RobCheckFailed = 2,  ///< eformat ROB fragment check failed
    Incomplete = 3,      ///< words left in the ROB after decoding
    TooShort = 4,        ///< fewer words than the minimum packet size
    FlxStatus = 5,       ///< FELIX header status != 0
    FlxLength = 6,       ///< FELIX header length inconsistent with available data
    OutOfRange = 7,      ///< attempt to read beyond the end of a packet
    NoProgress = 8,      ///< a packet decoder consumed no words
  };

  constexpr std::string_view toString(const CommonError code) {
    switch (code) {
      case CommonError::Unknown:        return "Unknown exception";
      case CommonError::RobCheckFailed: return "ROB fragment check failed";
      case CommonError::Incomplete:     return "Words left after decoding";
      case CommonError::TooShort:       return "Data shorter than minimum packet size";
      case CommonError::FlxStatus:      return "FELIX header status not 0";
      case CommonError::FlxLength:      return "FELIX header length inconsistent";
      case CommonError::OutOfRange:     return "Read beyond the end of the packet";
      case CommonError::NoProgress:     return "Packet decoder consumed no words";
    }
    return "Undefined";
  }
  constexpr const char* errorCategoryName(CommonError) { return "MuonCommon"; }
  inline std::error_code make_error_code(const CommonError e) { return makeErrorCode(e); }

  enum class Severity : int { Warning = 0, Error = 1 };

  /// @brief An error/warning recorded while decoding a ROB
  struct DecodeError {
    std::error_code code;
    Severity severity{Severity::Error};
    std::size_t wordOffset{0};  ///< offset (in 32-bit words) in the ROD data where the packet started
    std::string message;
  };

  /**
   * @brief Exception thrown by packet/elink decoders
   *
   * wordsToSkip tells the ROB decoder loop how to recover:
   *  - StopDecoding: stop decoding the rest of the ROB
   *  - SkipPacket: skip the packet using the length in its FELIX header (if readable)
   *  - any other value: skip that number of words and continue
   */
  class DecodeException : public std::exception {
   public:
    static constexpr std::size_t StopDecoding = 0;
    static constexpr std::size_t SkipPacket = std::numeric_limits<std::size_t>::max();

    DecodeException(const std::error_code code, std::string message, const std::size_t wordsToSkip = StopDecoding)
        : m_code(code), m_message(std::move(message)), m_wordsToSkip(wordsToSkip) {}

    const char* what() const noexcept override { return m_message.c_str(); }
    const std::error_code& code() const { return m_code; }
    std::size_t wordsToSkip() const { return m_wordsToSkip; }

   private:
    std::error_code m_code;
    std::string m_message;
    std::size_t m_wordsToSkip;
  };

}  // namespace MuonR4::bs

template <>
struct std::is_error_code_enum<MuonR4::bs::CommonError> : std::true_type {};

#endif  // MUONCOMMONBYTESTREAM_DECODEERROR_H
