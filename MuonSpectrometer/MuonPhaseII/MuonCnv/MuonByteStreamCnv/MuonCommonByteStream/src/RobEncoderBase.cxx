/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonCommonByteStream/RobEncoderBase.h"

#include <array>
#include <stdexcept>

namespace MuonR4::bs {

  namespace {
    /// sets the ROD data pointer for the duration of encode(), also if encodePackets() throws
    class RodDataScope {
     public:
      RodDataScope(std::vector<uint32_t>*& ptr, std::vector<uint32_t>& rodData) : m_ptr(ptr) { m_ptr = &rodData; }
      ~RodDataScope() { m_ptr = nullptr; }
      RodDataScope(const RodDataScope&) = delete;
      RodDataScope& operator=(const RodDataScope&) = delete;

     private:
      std::vector<uint32_t>*& m_ptr;
    };
  }  // namespace

  std::size_t RobEncoderBase::encode(const uint32_t rodSourceId, std::vector<uint32_t>& rodData) {
    if (m_rodData) throw std::logic_error("RobEncoderBase::encode called recursively");
    const std::size_t before = rodData.size();
    const RodDataScope scope(m_rodData, rodData);
    encodePackets(rodSourceId);
    return rodData.size() - before;
  }

  std::map<uint32_t, std::vector<uint32_t>> RobEncoderBase::encode(const std::span<const uint32_t> rodSourceIds) {
    std::map<uint32_t, std::vector<uint32_t>> rods;
    for (const uint32_t id : rodSourceIds) {
      if (rods.contains(id)) throw std::invalid_argument("RobEncoderBase::encode: duplicated ROD source id");
      encode(id, rods[id]);
    }
    return rods;
  }

  void RobEncoderBase::addPacket(const uint32_t elinkWord, const BitWriter& payload, const uint16_t felixStatus) {
    if (!m_rodData) throw std::logic_error("RobEncoderBase::addPacket called outside encodePackets()");
    const std::array<uint32_t, FelixHeader::s_headerWords> header =
        FelixHeader::encode(elinkWord, payload.position(), felixLengthUnit(), felixStatus);
    m_rodData->insert(m_rodData->end(), header.begin(), header.end());
    m_rodData->insert(m_rodData->end(), payload.words().begin(), payload.words().end());
  }

}  // namespace MuonR4::bs
