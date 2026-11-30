// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

// Local include(s).
#include "SingleQueueSvc.h"

// AthAlpaka include(s).
#include "AthAlpakaInterfaces/AlpakaTypes.h"

// System include(s).
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <exception>
#include <memory>

namespace AthAlpaka {

StatusCode SingleQueueSvc::initialize() {

  try {
    const auto deviceIndex =
        static_cast<std::size_t>(std::max(m_deviceID.value(), 0));
    const Device device = ::alpaka::getDevByIdx(Platform{}, deviceIndex);
    m_queue.set(std::make_unique<Queue>(device));
  } catch (const std::exception& e) {
    ATH_MSG_ERROR("Failed to initialize single Alpaka queue on device {}: {}",
                  m_deviceID.value(), e.what());
    return StatusCode::FAILURE;
  }

  ATH_MSG_INFO("Initialized Alpaka queue on device: {}", m_queue.deviceName());

  return StatusCode::SUCCESS;
}

const QueueHandle* SingleQueueSvc::queue(const EventContext&) const {
  assert(m_queue);
  return &m_queue;
}

}  // namespace AthAlpaka

