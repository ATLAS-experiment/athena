/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonCommonByteStream/ElinkBase.h"

namespace MuonR4::bs {

  // FelixHeader guarantees s_headerWords <= packetWords() <= data.size()
  ElinkBase::ElinkBase(const std::span<const uint32_t> data, const LengthUnit unit)
      : FelixHeader(data, unit), m_packet(data.first(packetWords())) {}

}  // namespace MuonR4::bs
