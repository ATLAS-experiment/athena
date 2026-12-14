/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAODTRIGGER_VERSIONS_MUCTPIRESULTAUXINFO_V1_H
#define XAODTRIGGER_VERSIONS_MUCTPIRESULTAUXINFO_V1_H

// System include(s):
#include <cstdint>
#include <vector>

// EDM include(s):
#include "xAODCore/AuxInfoBase.h"
#include "AthLinks/ElementLink.h"
#include "xAODTrigger/MuonRoIContainer.h"

// Local include(s):
#include "xAODTrigger/versions/MUCTPIResult_v1.h"

namespace xAOD {

  /**
  * @class MUCTPIResultAuxInfo_v1
  * @brief Auxiliary store for MUCTPIResult_v1
  *
  * This is provisional until the MUCTPI readout format is frozen
  */

  class MUCTPIResultAuxInfo_v1 : public AuxInfoBase {

  public:
    /**
    * @brief Default constructor
    */
    MUCTPIResultAuxInfo_v1();

  private:

    // Header and TTC information
    uint8_t offset;               // Readout window offset (0-31)
    uint8_t window;               // Readout window size (1-32)
    uint16_t triggerType;         // Trigger type
    uint16_t triggerBCID;         // Triggered BCID
    uint32_t orbitID;             // Orbit ID
    uint32_t runNumber;           // Run number
    uint64_t L1ID;                // L1 identifier

    // Timeslice information, one entry per slice in slice order
    std::vector<uint16_t> timesliceBCIDs;                                 // Timeslice BCID
    std::vector<char> timesliceMultiplicityFlags;                         // Whether the slice has multiplicity data
    std::vector<uint8_t> timesliceCandidateCounts;                        // Number of candidates in the slice

    // Per-candidate information, one entry per candidate, grouped by slice in slice order
    std::vector<ElementLink<xAOD::MuonRoIContainer>> candidateMuonRoILinks; // Link to the xAOD::MuonRoI of the candidate
    std::vector<uint8_t> candidateMSPNumbers;                               // MSP number (0=side A/MSP0, 1=side A/MSP1, 2=side C/MSP0, 3=side C/MSP1)
    std::vector<uint8_t> candidateFibreNumbers;                             // MUCTPI to Global readout fibre number (0-2)
    std::vector<uint8_t> candidateBoardIDs;                                 // Sector logic board ID
    std::vector<char> candidateGlobalFlags;                                 // Global flag
    std::vector<char> candidateVetoFlags;                                   // Veto flag
    std::vector<char> candidateErrorFlags;                                  // Error flag

    // Multiplicity information of every slice and MSP, by slice and then by MSP
    std::vector<uint32_t> multiplicityBits;                               // Muon threshold multiplicity bits sent to CTP, MUCTPI_TO_CTP_NUMBER_OF_WORDS 32-bit words per slice and MSP

    // The overflow flags are not stored yet
    // They can be added here once their definition in the Phase-II readout is known

    // The ROD status words and data status flags that would be available in a MUCTPI readout ROB are not stored yet
    // They can be added here once their definition in the Phase-II readout is known

  }; // class MUCTPIResultAuxInfo_v1

} // namespace xAOD

// Declare the inheritance of the type:
#include "xAODCore/BaseInfo.h"
SG_BASE( xAOD::MUCTPIResultAuxInfo_v1, xAOD::AuxInfoBase );

#endif // XAODTRIGGER_VERSIONS_MUCTPIRESULTAUXINFO_V1_H
