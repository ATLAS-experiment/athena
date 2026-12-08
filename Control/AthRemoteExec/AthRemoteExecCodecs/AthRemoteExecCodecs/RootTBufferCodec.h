/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECCODECS_ROOTTBUFFERCODEC_H
#define ATHREMOTEEXECCODECS_ROOTTBUFFERCODEC_H

#include <AthRemoteExecCore/PayloadCodecBase.h>
#include <AthenaBaseComps/IDynamicDataConsumer.h>
#include <GaudiKernel/ClassID.h>
#include <GaudiKernel/IClassIDSvc.h>
#include <GaudiKernel/ServiceHandle.h>
#include <StoreGate/VarHandleKey.h>

#include <optional>
#include <string>
#include <vector>

namespace AthRemoteExec {

class RootTBufferCodec : public PayloadCodecBase, virtual public IDynamicDataConsumer {
public:
  using PayloadCodecBase::PayloadCodecBase;

  virtual const std::string& encoding() const override { return s_encoding; }

  virtual bool updateDataNeeds(const std::vector<const DataObjID*>& input_data_in,
                               const std::vector<const DataObjID*>& output_data_in,
                               std::vector<Gaudi::DataHandle*>& new_input_handles,
                               std::vector<Gaudi::DataHandle*>& new_output_handles) override;

private:
  virtual StatusCode initializeBoundary() override final;
  virtual StatusCode doDecode(const EventContext& ctx, IProxyDict& store, const Payload& payload) const override final;
  virtual StatusCode doEncode(const EventContext& ctx, IProxyDict& store, Payload& payload,
                              const std::vector<const IPayloadCodec*>& alsoCrossing,
                              std::vector<std::string>& dangling) const override final;

  /// Use ClassIDSvc to map declared typename into CLID
  StatusCode resolveClid(CLID& clid);

  ServiceHandle<IClassIDSvc> m_clidSvc{this, "ClassIDSvc", "ClassIDSvc", "Resolves type names to CLIDs"};
  CLID m_clid = CLID_NULL;

  /// Built in initializeBoundary(), once there is a CLID to build it from.
  std::optional<SG::VarHandleKey> m_boundary;
  bool m_declared = false;

  inline static constinit const std::string s_encoding = "root-tbuffer";
};

}  // namespace AthRemoteExec

#endif  // ATHREMOTEEXECCODECS_ROOTTBUFFERCODEC_H
