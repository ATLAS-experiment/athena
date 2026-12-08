/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ATHREMOTEEXECCODECS_TEST_TBUFFER_UTILS_H
#define ATHREMOTEEXECCODECS_TEST_TBUFFER_UTILS_H

/**
 * @file test_tbuffer_utils.h
 * @brief Everything that's needed to test the root-tbuffer codec with an
 *        Athena job.
 */

#include <AthenaBaseComps/AthReentrantAlgorithm.h>
#include <AthenaKernel/CLASS_DEF.h>
#include <StoreGate/ReadHandleKey.h>
#include <StoreGate/WriteHandleKey.h>
#include <TH1D.h>

#include <atomic>

namespace AthRemoteExec {

/// Client side: create the monitoring histogram with a known content
class test_RootObjectCreateAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

private:
  SG::WriteHandleKey<TH1D> m_output{this, "Output", "",
                                    "Key for the created histogram"};
};

/// Server side: modify the decoded histogram for the return trip
class test_RootObjectModifyAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

private:
  SG::ReadHandleKey<TH1D> m_input{this, "Input", "", "Histogram to modify"};
  SG::WriteHandleKey<TH1D> m_output{this, "Output", "",
                                    "Key for the modified histogram"};
};

/// Client side: verify the returned histogram carries the expected changes
class test_RootObjectVerifyAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;
  virtual StatusCode finalize() override;

private:
  SG::ReadHandleKey<TH1D> m_input{this, "Input", "", "Histogram that came back"};

  mutable std::atomic<size_t> m_checked{0};
};

}  // namespace AthRemoteExec

CLASS_DEF(TH1D, 1245893364, 1)

#endif  // ATHREMOTEEXECCODECS_TEST_TBUFFER_UTILS_H
