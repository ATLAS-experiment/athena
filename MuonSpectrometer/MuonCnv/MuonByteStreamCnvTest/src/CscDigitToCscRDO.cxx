/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "CscDigitToCscRDO.h"

StatusCode CscDigitToCscRDO::initialize() {
    ATH_CHECK(m_digTool.retrieve());
    ATH_MSG_DEBUG("Retrieved CSC Digit -> RDO Tool.");
    return StatusCode::SUCCESS;
}

StatusCode CscDigitToCscRDO::execute(const EventContext& ctx) {
    ATH_MSG_DEBUG("in execute()");
    return m_digTool->digitize(ctx);
}
