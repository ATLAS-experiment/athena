/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "xAODMuonRawData/versions/sTgcRDO_v1.h"

#include "xAODMuonRawData/versions/AccessorMacros.h"

namespace xAOD {

  using MuonRawDataDetail::s_stgcPrefix;

  MUONRDO_IMPLEMENT_SETTER_GETTER(sTgcRDO_v1, s_stgcPrefix, std::uint8_t, gasGap, setGasGap)
  MUONRDO_IMPLEMENT_SETTER_GETTER(sTgcRDO_v1, s_stgcPrefix, std::uint16_t, channel, setChannel)
  MUONRDO_IMPLEMENT_SETTER_GETTER(sTgcRDO_v1, s_stgcPrefix, std::uint16_t, tdo, setTdo)
  MUONRDO_IMPLEMENT_SETTER_GETTER(sTgcRDO_v1, s_stgcPrefix, std::uint16_t, pdo, setPdo)
  MUONRDO_IMPLEMENT_SETTER_GETTER(sTgcRDO_v1, s_stgcPrefix, std::uint8_t, relBcId, setRelBcId)

  sTgcRDO_v1::ChannelType sTgcRDO_v1::channelType() const {
    static const SG::ConstAccessor<std::uint8_t> acc{std::string{s_stgcPrefix} + "channelType"};
    return static_cast<ChannelType>(acc(*this));
  }
  void sTgcRDO_v1::setChannelType(const ChannelType type) {
    static const SG::Accessor<std::uint8_t> acc{std::string{s_stgcPrefix} + "channelType"};
    acc(*this) = static_cast<std::uint8_t>(type);
  }

}  // namespace xAOD
