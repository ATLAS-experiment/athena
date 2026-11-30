// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

// Local include(s).
#include "QueueSvcAdaptorTool.h"

// System include(s).
#include <cassert>

namespace AthAlpaka {

StatusCode QueueSvcAdaptorTool::initialize() {

  if (m_svc.empty()) {
    ATH_MSG_FATAL("Property 'QueueSvc' is empty! A valid IAlpakaQueueSvc must be provided.");
    return StatusCode::FAILURE;
  }

  // Retrieve the "wrapped" service.
  ATH_CHECK(m_svc.retrieve());

  // Return gracefully.
  return StatusCode::SUCCESS;
}

const QueueHandle* QueueSvcAdaptorTool::queue(const EventContext& ctx) const {

  // Just return the queue provided by the service.
  assert(m_svc.isValid());
  return m_svc->queue(ctx);
}

}  // namespace AthAlpaka

