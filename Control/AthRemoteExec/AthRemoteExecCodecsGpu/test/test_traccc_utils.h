/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECCODECSGPU_TEST_TRACCC_UTILS_H
#define ATHREMOTEEXECCODECSGPU_TEST_TRACCC_UTILS_H

#include <ActsGPUEvent/TracccMeasurementCollection.h>
#include <ActsGPUEvent/TracccSeedCollection.h>
#include <ActsGPUEvent/TracccSiliconCellCollection.h>
#include <ActsGPUEvent/TracccSiliconClusterCollection.h>
#include <ActsGPUEvent/TracccSpacepointCollection.h>
#include <ActsGPUEvent/TracccTrackContainer.h>
#include <ActsGPUEvent/TracccTrkParamCollection.h>
#include <AthRemoteExecCodecsGpu/TracccEdmTraits.h>
#include <AthenaBaseComps/AthReentrantAlgorithm.h>
#include <StoreGate/ReadHandleKey.h>

// clang-format off
#include <traccc/edm/measurement_collection.hpp>
#include <traccc/edm/seed_collection.hpp>
#include <traccc/edm/silicon_cell_collection.hpp>
#include <traccc/edm/silicon_cluster_collection.hpp>
#include <traccc/edm/spacepoint_collection.hpp>
#include <traccc/edm/track_container.hpp>
#include <traccc/edm/track_parameters.hpp>
// clang-format on

#include <atomic>

namespace AthRemoteExec {

/// Test algorithm printing the size of a traccc collection buffer that a codec
/// placed in StoreGate.
template <typename COLL>
class test_TracccSizeAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;
  virtual StatusCode finalize() override;

private:
  SG::ReadHandleKey<typename COLL::buffer> m_collection{this, "Collection", "", "Key of the collection buffer"};

  mutable std::atomic<size_t> m_checked{0};
};

class test_TracccCellSizeAlg final : public test_TracccSizeAlg<traccc::edm::silicon_cell_collection> {
public:
  using test_TracccSizeAlg::test_TracccSizeAlg;
};

class test_TracccClusterSizeAlg final : public test_TracccSizeAlg<traccc::edm::silicon_cluster_collection> {
public:
  using test_TracccSizeAlg::test_TracccSizeAlg;
};

class test_TracccTrackContainerSizeAlg final
    : public test_TracccSizeAlg<traccc::edm::track_container<traccc::default_algebra>> {
public:
  using test_TracccSizeAlg::test_TracccSizeAlg;
};

class test_TracccTrackParametersSizeAlg final
    : public test_TracccSizeAlg<Traits::VectorOf<traccc::bound_track_parameters<>>> {
public:
  using test_TracccSizeAlg::test_TracccSizeAlg;
};

}  // namespace AthRemoteExec

#endif  // ATHREMOTEEXECCODECSGPU_TEST_TRACCC_UTILS_H
