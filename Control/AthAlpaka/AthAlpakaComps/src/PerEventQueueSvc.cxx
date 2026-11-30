// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

// Local include(s).
#include "PerEventQueueSvc.h"

// AthAlpaka include(s).
#include "AthAlpakaInterfaces/AlpakaTypes.h"

// System include(s).
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <exception>
#include <iterator>
#include <memory>
#include <utility>

namespace AthAlpaka {

StatusCode PerEventQueueSvc::initialize() {

  try {
    // Create one queue for every event slot (plus one for the invalid slot),
    // each of them directly on the configured device.
    const auto deviceIndex =
        static_cast<std::size_t>(std::max(m_deviceID.value(), 0));
    const Device device = ::alpaka::getDevByIdx(Platform{}, deviceIndex);
    auto queues = std::make_unique<SlotQueues>();
    for (QueueHandle& handle : *queues) {
      handle.set(std::make_unique<Queue>(device));
    }
    m_queues = std::move(queues);
  } catch (const std::exception& e) {
    ATH_MSG_ERROR("Failed to initialize Alpaka queues on device {}: {}",
                  m_deviceID.value(), e.what());
    return StatusCode::FAILURE;
  }

  ATH_MSG_INFO("Initialized {} Alpaka queue(s) on device {}:",
               std::distance(m_queues->begin(), m_queues->end()),
               m_deviceID.value());
  for (const QueueHandle& handle : *m_queues) {
    ATH_MSG_INFO("  - {}", handle.deviceName());
  }

  return StatusCode::SUCCESS;
}

const QueueHandle* PerEventQueueSvc::queue(const EventContext& ctx) const {
  assert(m_queues);
  return m_queues->get(ctx);
}

}  // namespace AthAlpaka

