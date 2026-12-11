/*
    Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef WTASimTypes_h
#define WTASimTypes_h

#include "WTAFixedInt.h"

const float fl_ETA_MAX = 5.0;
const float fl_PHI_MAX = 3.14159265;
#ifdef BITWISE_SIMULATION
// Declare custom types here
// All Tower FixedInt are declared as 64 bit word
// Bit-widths are set by WTAParameters (run-time)
typedef FixedInt<64> pt_t;
typedef FixedInt<64> eta_t;
typedef FixedInt<64> phi_t;
typedef FixedInt<64> m_t;
typedef FixedInt<64> tech_t;
typedef FixedInt<64> tobn_t; // Total TobN bits
typedef FixedInt<64> ring0_tobn_t; // TobN per ring bits
typedef FixedInt<64> ring1_tobn_t;
typedef FixedInt<64> ring2_tobn_t;
typedef FixedInt<64> ring3_tobn_t;
typedef FixedInt<64> ring4_tobn_t;
const phi_t PI = 32;
const tech_t R_PAR = 4;
const tech_t LSB = 250; // 250 MeV
const eta_t ETA_MIN = 0;
const eta_t ETA_MAX = 99;
const eta_t ETA_LEN = 100;
const float ETA_WIDTH = (fl_ETA_MAX - (-fl_ETA_MAX)) / ETA_LEN; // Widths are used in f<->i conversion
const phi_t PHI_MIN = 0;
const phi_t PHI_MAX = 63;
const phi_t PHI_LEN = 64;
const phi_t HALF_PHI_LEN = PHI_LEN / 2;
const float PHI_WIDTH = (fl_PHI_MAX - (-fl_PHI_MAX)) / PHI_LEN;
const tech_t CORE_DIST = 8;
#elif defined(INTEGER_SIMULATION)
typedef long long int pt_t;
typedef long long int eta_t;
typedef long long int phi_t;
typedef long long int m_t;
typedef long long int tech_t;
typedef long long int tobn_t;
typedef long long int ring0_tobn_t;
typedef long long int ring1_tobn_t;
typedef long long int ring2_tobn_t;
typedef long long int ring3_tobn_t;
typedef long long int ring4_tobn_t;
const phi_t PI = 32;
const tech_t R_PAR = 4;
const tech_t LSB = 250; // 250 MeV
const eta_t ETA_MIN = 0;
const eta_t ETA_MAX = 99;
const eta_t ETA_LEN = 100;
const float ETA_WIDTH = (fl_ETA_MAX - (-fl_ETA_MAX)) / ETA_LEN; // Widths are used in f<->i conversion
const phi_t PHI_MIN = 0;
const phi_t PHI_MAX = 63;
const phi_t PHI_LEN = 64;
const phi_t HALF_PHI_LEN = PHI_LEN / 2;
const float PHI_WIDTH = (fl_PHI_MAX - (-fl_PHI_MAX)) / PHI_LEN;
const tech_t CORE_DIST = 8;
#elif defined(FLOATING_POINT_SIMULATION) || defined(__CPPCHECK__)
typedef float pt_t;
typedef float eta_t;
typedef float phi_t;
typedef float m_t;
typedef float tech_t;
typedef long long int tobn_t;
typedef long long int ring0_tobn_t;
typedef long long int ring1_tobn_t;
typedef long long int ring2_tobn_t;
typedef long long int ring3_tobn_t;
typedef long long int ring4_tobn_t;
const phi_t PI = 3.14159265;
const tech_t R_PAR = 0.4;
const eta_t ETA_MIN = -2.5;
const eta_t ETA_MAX = 2.5;
const tech_t ETA_LEN = 5.0;
const phi_t PHI_MIN = -PI;
const phi_t PHI_MAX = PI;
const phi_t PHI_LEN = 2 * PI;
const tech_t CORE_DIST = 0.8;
#else
#error "Simulation type not defined. Define either BITWISE_SIMULATION or FLOATING_POINT_SIMULATION."
#endif

#endif
