/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "xAODMuonRawData/versions/MmRDO_v1.h"

#include "xAODMuonRawData/versions/AccessorMacros.h"

namespace xAOD {

  using MuonRawDataDetail::s_mmPrefix;

  MUONRDO_IMPLEMENT_SETTER_GETTER(MmRDO_v1, s_mmPrefix, std::uint8_t, gasGap, setGasGap)
  MUONRDO_IMPLEMENT_SETTER_GETTER(MmRDO_v1, s_mmPrefix, std::uint16_t, channel, setChannel)
  MUONRDO_IMPLEMENT_SETTER_GETTER(MmRDO_v1, s_mmPrefix, std::uint16_t, tdo, setTdo)
  MUONRDO_IMPLEMENT_SETTER_GETTER(MmRDO_v1, s_mmPrefix, std::uint16_t, pdo, setPdo)
  MUONRDO_IMPLEMENT_SETTER_GETTER(MmRDO_v1, s_mmPrefix, std::uint8_t, relBcId, setRelBcId)

}  // namespace xAOD
