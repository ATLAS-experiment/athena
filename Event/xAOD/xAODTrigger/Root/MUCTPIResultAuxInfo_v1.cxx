/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Local include(s):
#include "xAODTrigger/versions/MUCTPIResultAuxInfo_v1.h"

namespace xAOD {

  MUCTPIResultAuxInfo_v1::MUCTPIResultAuxInfo_v1()
    : AuxInfoBase() {

    //================================= HEADER AND TTC INFORMATION =================================
    AUX_VARIABLE( offset );               // Readout window offset
    AUX_VARIABLE( window );               // Readout window size
    AUX_VARIABLE( triggerType );          // Trigger type
    AUX_VARIABLE( triggerBCID );          // Trigger BCID
    AUX_VARIABLE( orbitID );              // Orbit ID
    AUX_VARIABLE( runNumber );            // Run number
    AUX_VARIABLE( L1ID );                 // L1 identifier

    //================================= TIMESLICE INFORMATION ======================================
    AUX_VARIABLE( timesliceBCIDs );              // Timeslice BCID of each slice
    AUX_VARIABLE( timesliceMultiplicityFlags );  // Multiplicity flag of each slice
    AUX_VARIABLE( timesliceCandidateCounts );    // Number of candidates of each slice

    //================================= PER-CANDIDATE INFORMATION ==================================
    AUX_VARIABLE( candidateMuonRoILinks ); // Link to the xAOD::MuonRoI of each candidate
    AUX_VARIABLE( candidateMSPNumbers );   // MSP number of each candidate (0-3)
    AUX_VARIABLE( candidateFibreNumbers ); // MUCTPI to Global readout fibre number of each candidate (0-2)
    AUX_VARIABLE( candidateBoardIDs );     // Sector logic board ID of each candidate
    AUX_VARIABLE( candidateGlobalFlags );  // Global flag of each candidate
    AUX_VARIABLE( candidateVetoFlags );    // Veto flag of each candidate
    AUX_VARIABLE( candidateErrorFlags );   // Error flag of each candidate

    //================================= MULTIPLICITY INFORMATION ===================================
    AUX_VARIABLE( multiplicityBits );     // Multiplicity bits to be sent to the CTP of every slice and MSP

    // The overflow flags are not stored yet
    // They can be added here once their definition in the Phase-II readout is known

    // The ROD status words and data status flags that would be available in a MUCTPI readout ROB are not stored yet
    // They can be added here once their definition in the Phase-II readout is known

  }

} // namespace xAOD
