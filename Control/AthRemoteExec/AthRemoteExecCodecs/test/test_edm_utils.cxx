/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "test_edm_utils.h"

#include <AthRemoteExecCodecs/Bytestream.h>
#include <AthenaKernel/BaseInfo.h>
#include <CxxUtils/StringUtils.h>
#include <CxxUtils/fpcompare.h>
#include <SGTools/BuiltinsClids.h>
#include <StoreGate/ReadHandle.h>
#include <StoreGate/WriteHandle.h>

#include <cstddef>
#include <cstring>

namespace AthRemoteExec {
StatusCode test_TrackParticleDecorateAlg::initialize() {
  ATH_CHECK(m_original.initialize());
  ATH_CHECK(m_copy.initialize());
  ATH_CHECK(m_copyAux.initialize());

  return StatusCode::SUCCESS;
}

StatusCode test_TrackParticleDecorateAlg::execute(const EventContext& ctx) const {
  SG::ReadHandle<xAOD::TrackParticleContainer> original(m_original, ctx);
  if (!original.isValid()) {
    ATH_MSG_ERROR("Nothing under '{}'", m_original.key());
    return StatusCode::FAILURE;
  }

  auto copy = std::make_unique<xAOD::TrackParticleContainer>();
  auto copyAux = std::make_unique<xAOD::TrackParticleAuxContainer>();
  copy->setStore(copyAux.get());

  const SG::AuxElement::Decorator<float> dec(m_decoration.value());
  for (const xAOD::TrackParticle* trk : *original) {
    auto* decorated = new xAOD::TrackParticle(*trk);
    copy->push_back(decorated);
    dec(*decorated) = decorated->pt() / 1000.f;
  }

  SG::WriteHandle<xAOD::TrackParticleAuxContainer> auxHandle(m_copyAux, ctx);
  ATH_CHECK(auxHandle.record(std::move(copyAux)));

  SG::WriteHandle<xAOD::TrackParticleContainer> handle(m_copy, ctx);
  ATH_CHECK(handle.record(std::move(copy)));

  ATH_MSG_INFO("Decorated {} track(s) of event {}", original->size(), ctx.eventID().event_number());

  return StatusCode::SUCCESS;
}

StatusCode test_TrackParticleVerifyAlg::initialize() {
  ATH_CHECK(m_original.initialize());
  ATH_CHECK(m_copy.initialize());

  return StatusCode::SUCCESS;
}

StatusCode test_TrackParticleVerifyAlg::execute(const EventContext& ctx) const {
  SG::ReadHandle<xAOD::TrackParticleContainer> original(m_original, ctx);
  if (!original.isValid()) {
    ATH_MSG_ERROR("Nothing under '{}'", m_original.key());
    return StatusCode::FAILURE;
  }

  SG::ReadHandle<xAOD::TrackParticleContainer> copy(m_copy, ctx);
  if (!copy.isValid()) {
    ATH_MSG_ERROR("Event {}: Nothing under '{}'", ctx.eventID().event_number(), m_copy.key());
    return StatusCode::FAILURE;
  }

  if (copy->size() != original->size()) {
    ATH_MSG_ERROR("Event {}: {} track(s) came back but {} were sent", ctx.eventID().event_number(), copy->size(),
                  original->size());
    return StatusCode::FAILURE;
  }

  const SG::AuxElement::ConstAccessor<float> dec(m_decoration.value());
  for (size_t i = 0; i < copy->size(); ++i) {
    const xAOD::TrackParticle* trkCopy = copy->at(i);
    const xAOD::TrackParticle* trkOrig = original->at(i);

    if (!dec.isAvailable(*trkCopy)) {
      ATH_MSG_ERROR("Event {}: Track {} carries no '{}'", ctx.eventID().event_number(), i, m_decoration.value());
      return StatusCode::FAILURE;
    }

    const float origPtGeV = trkOrig->pt() / 1000.f;
    const float copyPtGeV = dec(*trkCopy);
    if (!CxxUtils::fpcompare::equal(copyPtGeV, origPtGeV)) {
      ATH_MSG_ERROR("Event {}: Track {}: '{}' is {} but {} was expected", ctx.eventID().event_number(), i,
                    m_decoration.value(), copyPtGeV, origPtGeV);
      return StatusCode::FAILURE;
    }

    if (!CxxUtils::fpcompare::equal(trkCopy->pt(), trkOrig->pt())) {
      ATH_MSG_ERROR("Event {}: Track {}: pt is {} but {} was sent", ctx.eventID().event_number(), i, trkCopy->pt(),
                    trkOrig->pt());
      return StatusCode::FAILURE;
    }
  }

  ++m_checked;
  ATH_MSG_INFO("Event {}: {} track(s) verified", ctx.eventID().event_number(), copy->size());

  return StatusCode::SUCCESS;
}

StatusCode test_TrackParticleVerifyAlg::finalize() {
  ATH_MSG_INFO("Checked {} container(s)", m_checked.load());
  if (m_checked == 0) {
    ATH_MSG_ERROR("No containers were checked");
    return StatusCode::FAILURE;
  }

  return StatusCode::SUCCESS;
}

StatusCode test_LArRawChannelsVerifyAlg::initialize() {
  ATH_CHECK(m_original.initialize());
  ATH_CHECK(m_returned.initialize());

  return StatusCode::SUCCESS;
}

StatusCode test_LArRawChannelsVerifyAlg::execute(const EventContext& ctx) const {
  SG::ReadHandle<LArRawChannelContainer> original(m_original, ctx);
  if (!original.isValid()) {
    ATH_MSG_ERROR("Nothing under '{}'", m_original.key());
    return StatusCode::FAILURE;
  }

  SG::ReadHandle<LArRawChannelContainer> returned(m_returned, ctx);
  if (!returned.isValid()) {
    ATH_MSG_ERROR("Nothing under '{}'; the reply did not decode", m_returned.key());
    return StatusCode::FAILURE;
  }

  if (original->size() != returned->size()) {
    ATH_MSG_ERROR("Event {}: {} channel(s) under '{}' but {} under '{}'", ctx.eventID().event_number(),
                  original->size(), m_original.key(), returned->size(), m_returned.key());
    return StatusCode::FAILURE;
  }

  size_t mismatches = 0;
  for (size_t i = 0; i < original->size(); ++i) {
    const LArRawChannel& sent = (*original)[i];
    const LArRawChannel& back = (*returned)[i];

    if (sent.identify() != back.identify() || sent.energy() != back.energy() || sent.time() != back.time() ||
        sent.quality() != back.quality() || sent.provenance() != back.provenance() || sent.gain() != back.gain()) {
      ATH_MSG_ERROR(
          "Event {}: channel {} differs: id {} vs {}, energy {} vs {}, time {} vs {}, quality {} vs {}, "
          "provenance {} vs {}, gain {} vs {}",
          ctx.eventID().event_number(), i, sent.identify().get_compact(), back.identify().get_compact(), sent.energy(),
          back.energy(), sent.time(), back.time(), static_cast<int>(sent.quality()), static_cast<int>(back.quality()),
          static_cast<int>(sent.provenance()), static_cast<int>(back.provenance()), static_cast<int>(sent.gain()),
          static_cast<int>(back.gain()));
      ++mismatches;
    }
  }

  if (mismatches != 0) {
    ATH_MSG_ERROR("Event {}: {} LAR channel mismatch(es)", ctx.eventID().event_number(), mismatches);
    return StatusCode::FAILURE;
  }

  ++m_checked;
  ATH_MSG_INFO("Event {}: {} LAR channel(s) verified", ctx.eventID().event_number(), original->size());

  return StatusCode::SUCCESS;
}

StatusCode test_LArRawChannelsVerifyAlg::finalize() {
  ATH_MSG_INFO("Checked {} LArRawChannels container(s)", m_checked.load());
  if (m_checked == 0) {
    ATH_MSG_ERROR("No containers were checked");
    return StatusCode::FAILURE;
  }

  return StatusCode::SUCCESS;
}
}  // namespace AthRemoteExec

DECLARE_COMPONENT(AthRemoteExec::test_TrackParticleDecorateAlg)
DECLARE_COMPONENT(AthRemoteExec::test_TrackParticleVerifyAlg)
DECLARE_COMPONENT(AthRemoteExec::test_LArRawChannelsVerifyAlg)

// Add SG::BaseInfoBase for LAr container so it can be serialised by TriggerEDMSerialiserTool
namespace {
const SG::BaseInfoBase& s_larRawChannelsBaseInfo = SG::BaseInfo<LArRawChannelContainer>::baseinfo();
}  // namespace
