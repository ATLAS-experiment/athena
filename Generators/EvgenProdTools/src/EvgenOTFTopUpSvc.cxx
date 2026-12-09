/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAOD_ANALYSIS

#include "EvgenOTFTopUpSvc.h"

StatusCode EvgenOTFTopUpSvc::finalize() {
  ATH_MSG_INFO("Total on the fly generated events: " << m_nTotal << " over " << m_nIterations << " iterations.");
  return StatusCode::SUCCESS;
}

#endif
