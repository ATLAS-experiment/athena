/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "test_traccc_utils.h"

#include <StoreGate/ReadHandle.h>

#include <numeric>
#include <vecmem/utils/copy.hpp>

namespace AthRemoteExec {

template <typename COLL>
StatusCode test_TracccSizeAlg<COLL>::initialize() {
  ATH_CHECK(m_collection.initialize());

  return StatusCode::SUCCESS;
}

template <typename COLL>
StatusCode test_TracccSizeAlg<COLL>::execute(const EventContext& ctx) const {
  SG::ReadHandle<typename COLL::buffer> collection(m_collection, ctx);
  if (!collection.isValid()) {
    ATH_MSG_ERROR("Nothing under '{}'", m_collection.key());
    return StatusCode::FAILURE;
  }

  const vecmem::copy copy{};
  if constexpr (Traits::IsTrackContainer<COLL>::value) {
    const auto tracks = copy.get_size(collection->tracks);
    const auto states = copy.get_size(collection->states);
    ATH_MSG_INFO("Event {}: {} track(s), {} state(s) under '{}'", ctx.eventID().event_number(), tracks, states,
                 m_collection.key());
  } else if constexpr (Traits::IsJagged<COLL>::value) {
    const auto sizes = copy.get_sizes(*collection);
    const size_t elements = std::accumulate(sizes.begin(), sizes.end(), size_t{0});
    ATH_MSG_INFO("Event {}: {} row(s), {} element(s) under '{}'", ctx.eventID().event_number(), sizes.size(), elements,
                 m_collection.key());
  } else {
    const auto size = copy.get_size(*collection);
    ATH_MSG_INFO("Event {}: {} element(s) under '{}'", ctx.eventID().event_number(), size, m_collection.key());
  }

  ++m_checked;
  return StatusCode::SUCCESS;
}

template <typename COLL>
StatusCode test_TracccSizeAlg<COLL>::finalize() {
  ATH_MSG_INFO("Checked {} container(s)", m_checked.load());
  if (m_checked == 0) {
    ATH_MSG_ERROR("No containers were checked");
    return StatusCode::FAILURE;
  }

  return StatusCode::SUCCESS;
}

}  // namespace AthRemoteExec

DECLARE_COMPONENT(AthRemoteExec::test_TracccCellSizeAlg)
DECLARE_COMPONENT(AthRemoteExec::test_TracccClusterSizeAlg)
DECLARE_COMPONENT(AthRemoteExec::test_TracccTrackContainerSizeAlg)
DECLARE_COMPONENT(AthRemoteExec::test_TracccTrackParametersSizeAlg)
