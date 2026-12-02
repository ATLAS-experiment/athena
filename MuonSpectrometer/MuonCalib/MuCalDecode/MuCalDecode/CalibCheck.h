/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUCALDECODE_CALIBCHECK_H
#define MUCALDECODE_CALIBCHECK_H

namespace LVL2_MUON_CALIBRATION
 {
  int CalibCheckA ( void * ptr, uint32_t size=0);
  int CalibCheckB ( void * ptr, uint32_t size=0);
  int CalibCheck ( void * ptr, uint32_t size=0);
 }   // end of namespace LVL2_MUON_CALIBRATION

#endif // MUCALDECODE_CALIBCHECK_H
