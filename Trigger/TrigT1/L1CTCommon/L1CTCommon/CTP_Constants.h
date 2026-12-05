/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef L1CTCOMMON_CTP_CONSTANTS_H
#define L1CTCOMMON_CTP_CONSTANTS_H

#include <cstdint>

// Phase 2 CTP constants used by the simulation that are not part of the readout format.
// Anything needed to encode or decode the readout payload belongs in CTP_Dataformat.h.

namespace LVL1::CTPConstants {

   static constexpr uint32_t NUM_BUNCHGROUPS    = 32;
   static constexpr uint32_t NUM_RNDM_TRIGGERS  = 4;

   static constexpr uint32_t MAX_TRIG_ITEMS = 1024;
   static constexpr uint32_t MAX_TIP_TOTAL  = 1024;

   // Prescaling compares this many random bits with each item's cut
   static constexpr uint32_t PRESCALE_RANDOM_BITS = 24;

   // Global Trigger input, as stored in xAOD::GlobalCTP
   static constexpr uint32_t GLOBAL_INPUT_NUM_OPT_LINKS  = 8;
   static constexpr uint32_t GLOBAL_INPUT_NUM_WORDS      = 16;
   static constexpr uint32_t GLOBAL_INPUT_WORDS_PER_LINK = GLOBAL_INPUT_NUM_WORDS / GLOBAL_INPUT_NUM_OPT_LINKS;
   static constexpr uint32_t GLOBAL_INPUT_BITS_PER_WORD  = 64;
   static constexpr uint32_t GLOBAL_INPUT_BITS_PER_LINK  = GLOBAL_INPUT_WORDS_PER_LINK * GLOBAL_INPUT_BITS_PER_WORD;
   static constexpr uint32_t GLOBAL_INPUT_TOTAL_BITS     = GLOBAL_INPUT_NUM_WORDS * GLOBAL_INPUT_BITS_PER_WORD;

   // TODO: add the input sizes for MUCTPI, LEMO and calibration requests
   // once their input interfaces are finalised.

} // namespace LVL1::CTPConstants

#endif // L1CTCOMMON_CTP_CONSTANTS_H
