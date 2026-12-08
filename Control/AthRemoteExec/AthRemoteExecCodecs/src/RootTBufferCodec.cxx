/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include <AthRemoteExecCodecs/PayloadBucket.h>
#include <AthRemoteExecCodecs/RootTBuffer.h>
#include <AthRemoteExecCodecs/RootTBufferCodec.h>
#include <AthenaKernel/DataBucketBase.h>
#include <AthenaKernel/IProxyDict.h>
#include <SGTools/DataProxy.h>

namespace AthRemoteExec {

StatusCode RootTBufferCodec::resolveClid(CLID& clid) {
  if (m_clidSvc->getIDOfTypeName(schema(), clid).isFailure()) {
    ATH_MSG_ERROR("No CLID for '{}'", schema());
    return StatusCode::FAILURE;
  }

  if (auto streamable = RootTBuffer::canStream(schema()); !streamable) {
    ATH_MSG_ERROR(streamable.error().diagnostics);
    return StatusCode::FAILURE;
  }

  return StatusCode::SUCCESS;
}

StatusCode RootTBufferCodec::initializeBoundary() {
  ATH_CHECK(m_clidSvc.retrieve());
  ATH_CHECK(resolveClid(m_clid));

  m_boundary.emplace(m_clid, key(), writingToSG() ? Gaudi::DataHandle::Writer : Gaudi::DataHandle::Reader);

  ATH_MSG_DEBUG("Boundary '{}' is CLID {}, {} by this codec", key(), m_clid, writingToSG() ? "written" : "read");
  return StatusCode::SUCCESS;
}

bool RootTBufferCodec::updateDataNeeds(const std::vector<const DataObjID*>& /*input_data_in*/,
                                       const std::vector<const DataObjID*>& /*output_data_in*/,
                                       std::vector<Gaudi::DataHandle*>& new_input_handles,
                                       std::vector<Gaudi::DataHandle*>& new_output_handles) {
  if (m_declared || !m_boundary.has_value()) {
    return false;
  }

  if (writingToSG()) {
    new_output_handles.push_back(&m_boundary.value());
  } else {
    new_input_handles.push_back(&m_boundary.value());
  }
  m_declared = true;

  ATH_MSG_DEBUG("Declared {} to the parent algorithm", m_boundary->fullKey().fullKey());
  return true;
}

StatusCode RootTBufferCodec::doDecode(const EventContext& /*ctx*/, IProxyDict& store, const Payload& payload) const {
  auto object = RootTBuffer::fromBytes(payload.data, schema());
  if (!object) {
    ATH_MSG_ERROR("Could not decode '{}': {}", key(), object.error().diagnostics);
    return StatusCode::FAILURE;
  }

  SG::DataObjectSharedPtr<DataObject> bucket(new PayloadBucket(*object, m_clid, schema(), &RootTBuffer::destroy));
  if (store.recordObject(std::move(bucket), key(), true, false) == nullptr) {
    ATH_MSG_ERROR("Could not record '{}'", key());
    return StatusCode::FAILURE;
  }

  return StatusCode::SUCCESS;
}

StatusCode RootTBufferCodec::doEncode(const EventContext& /*ctx*/, IProxyDict& store, Payload& payload,
                                      const std::vector<const IPayloadCodec*>& /*alsoCrossing*/,
                                      std::vector<std::string>& /*dangling*/) const {
  SG::DataProxy* proxy = store.proxy(m_clid, key());
  DataObject* held = proxy != nullptr ? proxy->accessData() : nullptr;
  auto* bucket = dynamic_cast<DataBucketBase*>(held);
  if (bucket == nullptr || bucket->object() == nullptr) {
    ATH_MSG_ERROR("'{}' was not produced", key());
    return StatusCode::FAILURE;
  }

  auto data = RootTBuffer::toBytes(bucket->object(), schema());
  if (!data) {
    ATH_MSG_ERROR("Could not encode '{}': {}", key(), data.error().diagnostics);
    return StatusCode::FAILURE;
  }
  payload.data = std::move(*data);

  return StatusCode::SUCCESS;
}

}  // namespace AthRemoteExec
