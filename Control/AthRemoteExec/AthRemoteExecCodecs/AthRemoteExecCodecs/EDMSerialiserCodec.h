/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECCODECS_EDMSERIALISERCODEC_H
#define ATHREMOTEEXECCODECS_EDMSERIALISERCODEC_H

#include <AthRemoteExecCore/PayloadCodecBase.h>
#include <TrigOutputHandling/HLTResultMTMakerTool.h>

namespace AthRemoteExec {

/// Serialise EDM containers into bytes using TriggerEDMSerialiserTool
class EDMSerialiserCodec : public PayloadCodecBase {
public:
  using PayloadCodecBase::PayloadCodecBase;

  virtual const std::string& encoding() const override { return s_encoding; }

protected:
  virtual StatusCode initializeBoundary() override;

  virtual StatusCode doDecode(const EventContext& ctx, IProxyDict& store, const Payload& payload) const override;
  virtual StatusCode doEncode(const EventContext& ctx, IProxyDict& store, Payload& payload,
                              const std::vector<const IPayloadCodec*>& alsoCrossing,
                              std::vector<std::string>& dangling) const override;

private:
  SG::WriteHandleKey<HLT::HLTResultMT> m_decoded{this, "Decoded", "", "Container data to decode"};

  ToolHandle<HLTResultMTMakerTool> m_serialiser{this, "Serialiser", "", "Serialisation tool"};

  static const std::string s_encoding;
  /// Stream tag for intermediate HLT::HLTResultMT in encoding.
  static const eformat::helper::StreamTag s_streamTag;
  /// ModuleId for decoded/encoded HLT::HLTResultMT. Tied to @c s_streamTag.
  static constexpr uint16_t s_moduleId = 0;
};
}  // namespace AthRemoteExec

#endif  // ATHREMOTEEXECCODECS_EDMSERIALISERCODEC_H
