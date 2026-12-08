/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "test_tbuffer_utils.h"

#include <StoreGate/ReadHandle.h>
#include <StoreGate/WriteHandle.h>

#include <memory>
#include <string_view>

namespace AthRemoteExec {

StatusCode test_RootObjectCreateAlg::initialize() {
  ATH_CHECK(m_output.initialize());

  // Created, copied and decoded histograms must not register with gDirectory
  TH1::AddDirectory(false);

  return StatusCode::SUCCESS;
}

StatusCode test_RootObjectCreateAlg::execute(const EventContext& ctx) const {
  auto histogram = std::make_unique<TH1D>("TestHist", "original", 10, 0, 10);
  for (int bin = 1; bin <= 10; ++bin) {
    histogram->Fill(bin - 0.5, bin);
  }

  SG::WriteHandle<TH1D> output(m_output, ctx);
  ATH_CHECK(output.record(std::move(histogram)));

  return StatusCode::SUCCESS;
}

StatusCode test_RootObjectModifyAlg::initialize() {
  ATH_CHECK(m_input.initialize());
  ATH_CHECK(m_output.initialize());

  TH1::AddDirectory(false);

  return StatusCode::SUCCESS;
}

StatusCode test_RootObjectModifyAlg::execute(const EventContext& ctx) const {
  SG::ReadHandle<TH1D> input(m_input, ctx);
  if (!input.isValid()) {
    ATH_MSG_ERROR("Nothing under '{}'; the payload did not decode", m_input.key());
    return StatusCode::FAILURE;
  }

  auto modified = std::make_unique<TH1D>(*input);
  modified->SetTitle("modified");
  for (int i = 0; i < 3; ++i) {
    modified->Fill(4.5);
  }

  SG::WriteHandle<TH1D> output(m_output, ctx);
  ATH_MSG_INFO("Event {}: '{}' modified into '{}' with {} entries", ctx.eventID().event_number(), m_input.key(),
               m_output.key(), modified->GetEntries());
  ATH_CHECK(output.record(std::move(modified)));

  return StatusCode::SUCCESS;
}

StatusCode test_RootObjectVerifyAlg::initialize() {
  ATH_CHECK(m_input.initialize());

  return StatusCode::SUCCESS;
}

StatusCode test_RootObjectVerifyAlg::execute(const EventContext& ctx) const {
  SG::ReadHandle<TH1D> input(m_input, ctx);
  if (!input.isValid()) {
    ATH_MSG_ERROR("Nothing under '{}'; the reply did not decode", m_input.key());
    return StatusCode::FAILURE;
  }

  const TH1D* histogram = input.cptr();
  size_t mismatches = 0;

  if (histogram->GetTitle() != std::string_view("modified")) {
    ATH_MSG_ERROR("Event {}: histogram title is '{}' but 'modified' was expected", ctx.eventID().event_number(),
                  histogram->GetTitle());
    ++mismatches;
  }

  if (histogram->GetEntries() != 13) {
    ATH_MSG_ERROR("Event {}: histogram carries {} entries but 13 were expected", ctx.eventID().event_number(),
                  histogram->GetEntries());
    ++mismatches;
  }

  for (int bin = 1; bin <= 10; ++bin) {
    const double expected = bin == 5 ? 8.0 : static_cast<double>(bin);
    if (histogram->GetBinContent(bin) != expected) {
      ATH_MSG_ERROR("Event {}: bin {} has {} but {} was expected", ctx.eventID().event_number(), bin,
                    histogram->GetBinContent(bin), expected);
      ++mismatches;
    }
  }

  if (mismatches != 0) {
    ATH_MSG_ERROR("Event {}: {} histogram mismatch(es)", ctx.eventID().event_number(), mismatches);
    return StatusCode::FAILURE;
  }

  ++m_checked;
  ATH_MSG_INFO("Event {}: histogram verified", ctx.eventID().event_number());

  return StatusCode::SUCCESS;
}

StatusCode test_RootObjectVerifyAlg::finalize() {
  ATH_MSG_INFO("Checked {} histogram(s)", m_checked.load());
  if (m_checked == 0) {
    ATH_MSG_ERROR("No histograms were checked");
    return StatusCode::FAILURE;
  }

  return StatusCode::SUCCESS;
}

}  // namespace AthRemoteExec

DECLARE_COMPONENT(AthRemoteExec::test_RootObjectCreateAlg)
DECLARE_COMPONENT(AthRemoteExec::test_RootObjectModifyAlg)
DECLARE_COMPONENT(AthRemoteExec::test_RootObjectVerifyAlg)
