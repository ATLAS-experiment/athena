/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "xAODMuonRawData/versions/MuonRDO_v1.h"

#include <stdexcept>

#include "xAODMuonRawData/versions/AccessorMacros.h"

namespace xAOD {

  using MuonRawDataDetail::s_commonPrefix;

  MUONRDO_IMPLEMENT_SETTER_GETTER(MuonRDO_v1, s_commonPrefix, std::uint16_t, status, setStatus)

  IdentifierHash MuonRDO_v1::identifierHash() const {
    static const SG::ConstAccessor<IdentifierHash::value_type> acc{std::string{s_commonPrefix} + "identifierHash"};
    return IdentifierHash{acc(*this)};
  }
  void MuonRDO_v1::setIdentifierHash(const IdentifierHash hash) {
    static const SG::Accessor<IdentifierHash::value_type> acc{std::string{s_commonPrefix} + "identifierHash"};
    acc(*this) = hash.value();
  }

  bool MuonRDO_v1::hasFlag(const Flag flag) const { return (status() & static_cast<std::uint16_t>(flag)) != 0; }

  void MuonRDO_v1::setFlag(const Flag flag, const bool on) {
    const auto mask = static_cast<std::uint16_t>(flag);
    setStatus(static_cast<std::uint16_t>(on ? (status() | mask) : (status() & ~mask)));
  }

  bool MuonRDO_v1::isGood() const {
    return (status() & s_badFlags) == 0;
  }

  bool MuonRDO_v1::techFlag(const unsigned bit) const {
    if (bit >= s_nTechFlags) throw std::out_of_range("MuonRDO_v1: technology flag out of range");
    return (status() >> (s_firstTechFlagBit + bit)) & 1U;
  }

  void MuonRDO_v1::setTechFlag(const unsigned bit, const bool on) {
    if (bit >= s_nTechFlags) throw std::out_of_range("MuonRDO_v1: technology flag out of range");
    const auto mask = static_cast<std::uint16_t>(1U << (s_firstTechFlagBit + bit));
    setStatus(static_cast<std::uint16_t>(on ? (status() | mask) : (status() & ~mask)));
  }

}  // namespace xAOD
