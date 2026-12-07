/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "xAODMuonRawData/versions/MuonRobHeader_v1.h"

#include <stdexcept>

#include "xAODMuonRawData/versions/AccessorMacros.h"

namespace xAOD {

  using MuonRawDataDetail::s_robHeaderPrefix;

  MUONRDO_IMPLEMENT_SETTER_GETTER(MuonRobHeader_v1, s_robHeaderPrefix, std::uint32_t, sourceId, setSourceId)
  MUONRDO_IMPLEMENT_SETTER_GETTER(MuonRobHeader_v1, s_robHeaderPrefix, std::uint32_t, l1Id, setL1Id)
  MUONRDO_IMPLEMENT_SETTER_GETTER(MuonRobHeader_v1, s_robHeaderPrefix, std::uint16_t, bcId, setBcId)
  MUONRDO_IMPLEMENT_SETTER_GETTER(MuonRobHeader_v1, s_robHeaderPrefix, std::uint32_t, robStatus, setRobStatus)
  MUONRDO_IMPLEMENT_SETTER_GETTER(MuonRobHeader_v1, s_robHeaderPrefix, std::uint32_t, rodStatus, setRodStatus)
  MUONRDO_IMPLEMENT_SETTER_GETTER(MuonRobHeader_v1, s_robHeaderPrefix, std::uint32_t, nRDOs, setNRDOs)
  MUONRDO_IMPLEMENT_SETTER_GETTER(MuonRobHeader_v1, s_robHeaderPrefix, std::uint32_t, flags, setFlags)

  MuonRobHeader_v1::TechnologyIndex MuonRobHeader_v1::technology() const {
    static const SG::ConstAccessor<std::int8_t> acc{std::string{s_robHeaderPrefix} + "technology"};
    return static_cast<TechnologyIndex>(acc(*this));
  }
  void MuonRobHeader_v1::setTechnology(const TechnologyIndex technology) {
    static const SG::Accessor<std::int8_t> acc{std::string{s_robHeaderPrefix} + "technology"};
    acc(*this) = static_cast<std::int8_t>(technology);
  }

  bool MuonRobHeader_v1::hasFlag(const Flag flag) const { return (flags() & static_cast<std::uint32_t>(flag)) != 0; }

  void MuonRobHeader_v1::setFlag(const Flag flag, const bool on) {
    const auto mask = static_cast<std::uint32_t>(flag);
    setFlags(on ? (flags() | mask) : (flags() & ~mask));
  }

  bool MuonRobHeader_v1::techFlag(const unsigned bit) const {
    if (bit >= s_nTechFlags) throw std::out_of_range("MuonRobHeader_v1: technology flag out of range");
    return (flags() >> (s_firstTechFlagBit + bit)) & 1U;
  }

  void MuonRobHeader_v1::setTechFlag(const unsigned bit, const bool on) {
    if (bit >= s_nTechFlags) throw std::out_of_range("MuonRobHeader_v1: technology flag out of range");
    const std::uint32_t mask = 1U << (s_firstTechFlagBit + bit);
    setFlags(on ? (flags() | mask) : (flags() & ~mask));
  }

}  // namespace xAOD
