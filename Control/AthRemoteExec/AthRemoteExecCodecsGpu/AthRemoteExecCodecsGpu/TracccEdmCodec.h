/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECCODECSGPU_TRACCCEDMCODEC_H
#define ATHREMOTEEXECCODECSGPU_TRACCCEDMCODEC_H

#include <ActsGPUEvent/DeviceMeasurementContainersSG.h>
#include <ActsGPUEvent/TracccMeasurementCollection.h>
#include <ActsGPUEvent/TracccSeedCollection.h>
#include <ActsGPUEvent/TracccSiliconCellCollection.h>
#include <ActsGPUEvent/TracccSiliconClusterCollection.h>
#include <ActsGPUEvent/TracccSpacepointCollection.h>
#include <ActsGPUEvent/TracccTrackContainer.h>
#include <ActsGPUEvent/TracccTrkParamCollection.h>
#include <AthDeviceInterfaces/ICopyTool.h>
#include <AthDeviceInterfaces/IMemoryResourceTool.h>
#include <AthRemoteExecCodecsGpu/TracccEdmTraits.h>
#include <AthRemoteExecCore/PayloadCodecBase.h>
#include <CxxUtils/checker_macros.h>
#include <GaudiKernel/ToolHandle.h>
#include <StoreGate/ReadHandleKey.h>
#include <StoreGate/WriteHandleKey.h>

// clang-format off
#include <traccc/edm/measurement_collection.hpp>
#include <traccc/edm/seed_collection.hpp>
#include <traccc/edm/silicon_cell_collection.hpp>
#include <traccc/edm/silicon_cluster_collection.hpp>
#include <traccc/edm/spacepoint_collection.hpp>
#include <traccc/edm/track_container.hpp>
#include <traccc/edm/track_parameters.hpp>

#include <vecmem/containers/data/vector_buffer.hpp>
#include <vecmem/memory/host_memory_resource.hpp>
#include <vecmem/utils/copy.hpp>
// clang-format on

#include <string>
#include <vector>

namespace AthRemoteExec {

/// @tparam COLL a traccc collection, flat or jagged, or a @c VectorOf.
template <typename COLL>
class TracccEdmCodecBase : public PayloadCodecBase {
public:
  using PayloadCodecBase::PayloadCodecBase;
  using buffer_type = typename COLL::buffer;

  virtual const std::string& encoding() const override { return s_encoding; }

  CLID boundaryClid() const { return ClassID_traits<typename COLL::buffer>::ID(); }

protected:
  virtual StatusCode initializeBoundary() override;
  virtual StatusCode doDecode(const EventContext& ctx, IProxyDict& store, const Payload& payload) const override;
  virtual StatusCode doEncode(const EventContext& ctx, IProxyDict& store, Payload& payload,
                              const std::vector<const IPayloadCodec*>& alsoCrossing,
                              std::vector<std::string>& dangling) const override;

private:
  SG::WriteHandleKey<buffer_type> m_decoded{this, "Decoded", "", "Key for decoded collection"};
  SG::ReadHandleKey<buffer_type> m_encoded{this, "Encoded", "", "Key for encoded collection"};

  /// Tools for copying data from device to host
  /// @{
  ToolHandle<AthDevice::IMemoryResourceTool> m_hostMR{this, "HostMR", "", "Host memory resource"};
  ToolHandle<AthDevice::ICopyTool> m_copy{this, "CopyProviderTool", "", "vecmem::copy provider"};
  /// @}

  static const std::string s_encoding;
};

/// Encodings, defined in TracccEdmCodec.cxx
/// @{
template <>
const std::string TracccEdmCodecBase<traccc::edm::measurement_collection>::s_encoding;
template <>
const std::string TracccEdmCodecBase<traccc::edm::spacepoint_collection>::s_encoding;
template <>
const std::string TracccEdmCodecBase<traccc::edm::seed_collection>::s_encoding;
template <>
const std::string TracccEdmCodecBase<traccc::edm::silicon_cell_collection>::s_encoding;
template <>
const std::string TracccEdmCodecBase<traccc::edm::silicon_cluster_collection>::s_encoding;
template <>
const std::string TracccEdmCodecBase<traccc::edm::track_container<traccc::default_algebra>>::s_encoding;
template <>
const std::string TracccEdmCodecBase<Traits::VectorOf<traccc::bound_track_parameters<>>>::s_encoding;
/// @}

/// Codec for traccc measurements
class TracccMeasurementCodec final : public TracccEdmCodecBase<traccc::edm::measurement_collection> {
public:
  using TracccEdmCodecBase::TracccEdmCodecBase;
};

/// Codec for traccc SpacePoints
class TracccSpacepointCodec final : public TracccEdmCodecBase<traccc::edm::spacepoint_collection> {
public:
  using TracccEdmCodecBase::TracccEdmCodecBase;
};

/// Codec for traccc seeds
class TracccSeedCollectionCodec final : public TracccEdmCodecBase<traccc::edm::seed_collection> {
public:
  using TracccEdmCodecBase::TracccEdmCodecBase;
};

/// Codec for traccc cells
class TracccCellCodec final : public TracccEdmCodecBase<traccc::edm::silicon_cell_collection> {
public:
  using TracccEdmCodecBase::TracccEdmCodecBase;
};

/// Codec for traccc clusters
class TracccClusterCodec final : public TracccEdmCodecBase<traccc::edm::silicon_cluster_collection> {
public:
  using TracccEdmCodecBase::TracccEdmCodecBase;
};

/// Codec for traccc tracks
class TracccTrackContainerCodec final
    : public TracccEdmCodecBase<traccc::edm::track_container<traccc::default_algebra>> {
public:
  using TracccEdmCodecBase::TracccEdmCodecBase;
};

/// Codec for traccc track parameters
class TracccTrackParametersCodec final : public TracccEdmCodecBase<Traits::VectorOf<traccc::bound_track_parameters<>>> {
public:
  using TracccEdmCodecBase::TracccEdmCodecBase;
};

static_assert(std::is_same_v<Traits::VectorOf<traccc::bound_track_parameters<>>::buffer,
                             traccc::bound_track_parameters_collection_types::buffer>);

}  // namespace AthRemoteExec

#endif  // ATHREMOTEEXECCODECSGPU_TRACCCEDMCODEC_H
