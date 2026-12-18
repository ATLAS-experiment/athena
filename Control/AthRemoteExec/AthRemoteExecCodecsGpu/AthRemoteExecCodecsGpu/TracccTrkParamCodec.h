/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECCODECSGPU_TRACCCTRKPARAMCODEC_H
#define ATHREMOTEEXECCODECSGPU_TRACCCTRKPARAMCODEC_H

#include <ActsGPUEvent/TracccTrkParam.h>
#include <AthRemoteExecCore/PayloadCodecBase.h>
#include <StoreGate/ReadHandleKey.h>
#include <StoreGate/WriteHandleKey.h>

#include <expected>
#include <string>
#include <string_view>
#include <vector>

namespace AthRemoteExec {

/// @brief Codec for the packed seed track parameters of the g180 pipeline.
///
/// ActsTrk::TracccTrkParamHostCollection is what TracccTrkParamDeviceConverterAlg
/// leaves in host memory: one record per seed with the parameters (reduced
/// covariance) and the traccc measurement indices of the seed, which
/// TracccTrkParamConverterAlg turns into the initial parameters of the host CKF.
// (meas indices needed for deduplication)
///
/// The measurement indices point into the traccc measurement collection the
/// server made, so that collection has to cross as well, unchanged.
class TracccTrkParamCodec final : public PayloadCodecBase {
public:
  using PayloadCodecBase::PayloadCodecBase;
  using Collection = ActsTrk::TracccTrkParamHostCollection;
  using Record = ActsTrk::TracccTrkParam;

  virtual const std::string& encoding() const override { return s_encoding; }

  /// The payload for @c records: record count, record size, then the records.
  static std::string toBytes(const Collection& records);
  /// The records of @c data, or why @c data is not a payload of this codec.
  static std::expected<Collection, std::string> fromBytes(std::string_view data);

protected:
  virtual StatusCode initializeBoundary() override;
  virtual StatusCode doDecode(const EventContext& ctx, IProxyDict& store, const Payload& payload) const override;
  virtual StatusCode doEncode(const EventContext& ctx, IProxyDict& store, Payload& payload,
                              const std::vector<const IPayloadCodec*>& alsoCrossing,
                              std::vector<std::string>& dangling) const override;

private:
  SG::WriteHandleKey<Collection> m_decoded{this, "Decoded", "", "Key for the decoded records"};
  SG::ReadHandleKey<Collection> m_encoded{this, "Encoded", "", "Key for the records to encode"};

  static const std::string s_encoding;
};

}  // namespace AthRemoteExec

#endif  // ATHREMOTEEXECCODECSGPU_TRACCCTRKPARAMCODEC_H
