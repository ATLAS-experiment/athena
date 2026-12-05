/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef L1CTCOMMON_CTP_DATAFORMAT_H
#define L1CTCOMMON_CTP_DATAFORMAT_H

#include <cstdint>

// Phase 2 CTP readout format, successor to CTPdataformatVersion in tdaq-common.
// Other Phase 2 CTP constants are in CTP_Constants.h.
// Spec: Phase-2 CTP requirements and specifications, EDMS 2787779, Table 6.1 and Figure 6.1.

namespace LVL1::CTPDataformat {

   // Header field X = (header[X_WORD] >> X_SHIFT) & X_MASK; whole-word fields need only X_WORD.
   static constexpr uint32_t NUM_HEADER_WORDS = 6;

   static constexpr uint32_t PARTITION_TYPE_WORD  = 0;
   static constexpr uint32_t PARTITION_TYPE_SHIFT = 31;
   static constexpr uint32_t PARTITION_TYPE_MASK  = 0x1;
   static constexpr uint32_t PARTITION_WORD       = 0;
   static constexpr uint32_t PARTITION_SHIFT      = 29;
   static constexpr uint32_t PARTITION_MASK       = 0x3;
   static constexpr uint32_t WINDOW_WORD          = 0;
   static constexpr uint32_t WINDOW_SHIFT         = 24;
   static constexpr uint32_t WINDOW_MASK          = 0x1f;
   static constexpr uint32_t L1A_POSITION_WORD    = 0;
   static constexpr uint32_t L1A_POSITION_SHIFT   = 19;
   static constexpr uint32_t L1A_POSITION_MASK    = 0x1f;
   static constexpr uint32_t BCID_WORD            = 0;
   static constexpr uint32_t BCID_SHIFT           = 6;
   static constexpr uint32_t BCID_MASK            = 0xfff;
   static constexpr uint32_t L1ID_HIGH_WORD       = 0; // L1ID bits 37:32
   static constexpr uint32_t L1ID_HIGH_SHIFT      = 0;
   static constexpr uint32_t L1ID_HIGH_MASK       = 0x3f;

   static constexpr uint32_t L1ID_LOW_WORD        = 1; // L1ID bits 31:0

   static constexpr uint32_t ORBIT_ID_WORD        = 2;

   static constexpr uint32_t TRIGGER_TYPE_WORD    = 3;
   static constexpr uint32_t TRIGGER_TYPE_SHIFT   = 16;
   static constexpr uint32_t TRIGGER_TYPE_MASK    = 0xffff;
   static constexpr uint32_t LBID_WORD            = 3;
   static constexpr uint32_t LBID_SHIFT           = 0;
   static constexpr uint32_t LBID_MASK            = 0xffff;

   static constexpr uint32_t GPS_SEC_WORD         = 4;

   static constexpr uint32_t GPS_NANOSEC_WORD     = 5; // time since the last GPS second, in 5 ns steps
   static constexpr uint32_t GPS_NANOSEC_SHIFT    = 0;
   static constexpr uint32_t GPS_NANOSEC_MASK     = 0xfffffff;
   static constexpr uint32_t GPS_NANOSEC_STEP_NS  = 5; // nanoseconds = field * GPS_NANOSEC_STEP_NS

   // Payload: one block per bunch in the readout window, bunch n starting at
   // TIP_POS + n * DAQ_WORDS_PER_BUNCH
   static constexpr uint32_t BITS_PER_WORD = 32;
   static constexpr uint32_t TIP_WORDS = 32;
   static constexpr uint32_t TBP_WORDS = 32;
   static constexpr uint32_t TAP_WORDS = 32;
   static constexpr uint32_t TAV_WORDS = 32;
   static constexpr uint32_t DAQ_WORDS_PER_BUNCH = TIP_WORDS + TBP_WORDS + TAP_WORDS + TAV_WORDS; // 128

   static constexpr uint32_t TIP_POS = NUM_HEADER_WORDS;    // 6
   static constexpr uint32_t TBP_POS = TIP_POS + TIP_WORDS; // 38
   static constexpr uint32_t TAP_POS = TBP_POS + TBP_WORDS; // 70
   static constexpr uint32_t TAV_POS = TAP_POS + TAP_WORDS; // 102

   // Trailer, after the last bunch block
   // TODO: trailer word layout (link status, overflow and error flags) is not yet specified.
   static constexpr uint32_t NUM_TRAILER_WORDS = 1;

} // namespace LVL1::CTPDataformat

#endif // L1CTCOMMON_CTP_DATAFORMAT_H
