/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef L1CTCOMMON_MUCTPI_DATAFORMAT_H
#define L1CTCOMMON_MUCTPI_DATAFORMAT_H

#include <cstdint>

// Phase 2 MUCTPI data formats (SL to MUCTPI input data format included and MUCTPI data readout format will follow in future)

namespace LVL1::MUCTPIDataformat {

  //
  // Shifts and masks for RPC & TGC Sector Logic to MUCTPI data format
  //

  // Header information
  static constexpr uint32_t SL_TO_MUCTPI_BOARD_ID_SHIFT = 20;
  static constexpr uint32_t SL_TO_MUCTPI_BOARD_ID_MASK = 0x7F;
  static constexpr uint16_t SL_TO_MUCTPI_BOARD_ID_SYSTEM_SHIFT = 6;
  static constexpr uint16_t SL_TO_MUCTPI_BOARD_ID_SYSTEM_MASK = 0x1;
  static constexpr uint16_t SL_TO_MUCTPI_BOARD_ID_SIDE_SHIFT = 5;
  static constexpr uint16_t SL_TO_MUCTPI_BOARD_ID_SIDE_MASK = 0x1;
  static constexpr uint16_t SL_TO_MUCTPI_BOARD_ID_NUMBER_SHIFT = 0;
  static constexpr uint16_t SL_TO_MUCTPI_BOARD_ID_NUMBER_MASK = 0x1F;
  static constexpr uint32_t SL_TO_MUCTPI_FIBER_ID_SHIFT = 16;
  static constexpr uint32_t SL_TO_MUCTPI_FIBER_ID_MASK = 0b111;
  static constexpr uint32_t SL_TO_MUCTPI_BCID_SHIFT = 0;
  static constexpr uint32_t SL_TO_MUCTPI_BCID_MASK = 0xFFF;

  // Candidate information
  static constexpr uint32_t SL_TO_MUCTPI_PT_VAL_SHIFT = 24;
  static constexpr uint32_t SL_TO_MUCTPI_PT_VAL_MASK = 0xFF;
  static constexpr uint32_t SL_TO_MUCTPI_CHARGE_SHIFT = 23;
  static constexpr uint32_t SL_TO_MUCTPI_CHARGE_MASK = 0x1;
  static constexpr uint32_t SL_TO_MUCTPI_PHI_SHIFT = 14;
  static constexpr uint32_t SL_TO_MUCTPI_PHI_MASK = 0x1FF;
  static constexpr uint32_t SL_TO_MUCTPI_ETA_SHIFT = 0;
  static constexpr uint32_t SL_TO_MUCTPI_ETA_MASK = 0x3FFF;
  static constexpr uint32_t SL_TO_MUCTPI_PT_THRESHOLD_SHIFT = 0;
  static constexpr uint32_t SL_TO_MUCTPI_PT_THRESHOLD_MASK = 0xF;
  static constexpr uint32_t SL_TO_MUCTPI_MAG_SHIFT = 6;
  static constexpr uint32_t SL_TO_MUCTPI_MAG_MASK = 0x1;
  static constexpr uint32_t SL_TO_MUCTPI_MDT_SHIFT = 7;
  static constexpr uint32_t SL_TO_MUCTPI_MDT_MASK = 0x1;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_SHIFT = 8;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_MASK = 0xF;

  // Bits within the 4-bit CoinType field in candidate information
  // Barrel: 1st-3rd bit [0-2]: 0 = RPC0-RPC3, 1 = RPC0-RPC1-RPC2, 2 = RPC0-RPC1-RPC3, 3 = RPC0-RPC2-RPC3,
  //         4 = RPC1-RPC2-RPC3, 5 = RPC0-RPC1-RPC2-RPC3, 6 = RPC0 only. 4th bit [3]: Tile coincidence
  // Endcap: [0] NSW, [1] RPC BIS78, [2] TGC-EIL4, [3] Tile coincidence
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_RPC_SHIFT = 0;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_RPC_MASK = 0x7;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_NSW_SHIFT = 0;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_NSW_MASK = 0x1;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_RPC_BIS78_SHIFT = 1;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_RPC_BIS78_MASK = 0x1;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_TGC_EIL4_SHIFT = 2;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_TGC_EIL4_MASK = 0x1;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_TILE_SHIFT = 3;
  static constexpr uint32_t SL_TO_MUCTPI_COINTYPE_TILE_MASK = 0x1;

  // Placeholder conversion of the raw 8-bit pT value to GeV, linear from 0 (raw 0) to SL_TO_MUCTPI_PT_MAX_GEV (raw max)
  // The SL to MUCTPI format maps 0-100 GeV onto bins of equal width in 1/pT
  static constexpr float SL_TO_MUCTPI_PT_MAX_GEV = 100.0f;
  static constexpr float SL_TO_MUCTPI_PT_MAX_RAW = static_cast<float>(SL_TO_MUCTPI_PT_VAL_MASK);

  //
  // Shifts and masks for MUCTPI readout data format
  //

  // TODO: Add the MUCTPI readout format once it is concretely defined

  //
  // Limits of the MUCTPI readout data format
  //

  static constexpr unsigned READOUT_MAX_OFFSET = 31; // Readout window offset is 0-31
  static constexpr unsigned READOUT_MIN_WINDOW = 1;  // Readout window size is 1-32
  static constexpr unsigned READOUT_MAX_WINDOW = 32;
  static constexpr unsigned READOUT_MAX_CANDIDATES = 96;

  //
  // MUCTPI to CTP muon threshold multiplicity format
  //

  static constexpr unsigned MUCTPI_TO_CTP_NUMBER_OF_MULTIPLICITIES = 48;
  static constexpr unsigned MUCTPI_TO_CTP_BITS_PER_MULTIPLICITY = 3;
  static constexpr unsigned MUCTPI_TO_CTP_NUMBER_OF_MULTIPLICITY_BITS = MUCTPI_TO_CTP_NUMBER_OF_MULTIPLICITIES * MUCTPI_TO_CTP_BITS_PER_MULTIPLICITY;
  static constexpr unsigned MUCTPI_TO_CTP_BITS_PER_WORD = 32;
  static constexpr unsigned MUCTPI_TO_CTP_NUMBER_OF_WORDS = (MUCTPI_TO_CTP_NUMBER_OF_MULTIPLICITY_BITS + MUCTPI_TO_CTP_BITS_PER_WORD - 1) / MUCTPI_TO_CTP_BITS_PER_WORD;

} // namespace LVL1::MUCTPIDataformat

#endif // L1CTCOMMON_MUCTPI_DATAFORMAT_H
