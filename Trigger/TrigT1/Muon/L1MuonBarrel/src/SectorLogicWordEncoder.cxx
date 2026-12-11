/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "SectorLogicWordEncoder.h"

#include "L1CTCommon/MUCTPI_Dataformat.h"

namespace {

namespace bits = LVL1::MUCTPIDataformat;

constexpr std::uint32_t encodeField(const std::uint32_t value,
                                    const std::uint32_t shift,
                                    const std::uint32_t mask) {
  return (value & mask) << shift;
}

}  // namespace

namespace L1Muon::L1RPC {

SectorLogicWords SectorLogicWordEncoder::encode(
    const xAOD::L1RPCCandData& candidate) {
  SectorLogicWords words;
  words.candWord =
      encodeField(candidate.l1Pt(), bits::SL_TO_MUCTPI_PT_VAL_SHIFT,
                  bits::SL_TO_MUCTPI_PT_VAL_MASK) |
      encodeField(candidate.l1CandCharge(), bits::SL_TO_MUCTPI_CHARGE_SHIFT,
                  bits::SL_TO_MUCTPI_CHARGE_MASK) |
      encodeField(candidate.l1Phi(), bits::SL_TO_MUCTPI_PHI_SHIFT,
                  bits::SL_TO_MUCTPI_PHI_MASK) |
      encodeField(candidate.l1Eta(), bits::SL_TO_MUCTPI_ETA_SHIFT,
                  bits::SL_TO_MUCTPI_ETA_MASK);

  words.candExtraWord =
      encodeField(candidate.l1Threshold(),
                  bits::SL_TO_MUCTPI_PT_THRESHOLD_SHIFT,
                  bits::SL_TO_MUCTPI_PT_THRESHOLD_MASK) |
      encodeField(candidate.coinType(), bits::SL_TO_MUCTPI_COINTYPE_SHIFT,
                  bits::SL_TO_MUCTPI_COINTYPE_MASK);
  return words;
}

}  // namespace L1Muon::L1RPC
