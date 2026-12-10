/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef AthRemoteExecGrpc_GrpcClient_h
#define AthRemoteExecGrpc_GrpcClient_h
#include <AthRemoteExecWire/Client.h>

namespace AthRemoteExec {
class GrpcClient : public AthRemoteExec::Client {
 public:
  /// @param target host:port, e.g. "localhost:50051"
  explicit GrpcClient(const std::string& target);
  ~GrpcClient();

  GrpcClient(const GrpcClient&) = delete;
  GrpcClient& operator=(const GrpcClient&) = delete;

  /// Consume request, block and wait util the server replies, return reply.
  virtual ExecuteReply execute(const ExecuteRequest& request) override;

  /// List of available sequences. Empty on failure, with @c error describing
  /// what went wrong.
  virtual std::vector<SequenceInfo> listSequences(std::string* error = nullptr) override;

  /// Block until the server answers a ListSequences call or @c timeoutSeconds
  /// elapses. Lets a test client start before the server is up.
  virtual bool waitUntilReady(double timeoutSeconds) override;
private:
  // still hiding implementation to avoid exposing gRPC & protobuf classes in the header
  class Impl;
  std::unique_ptr<Impl> m_impl;
};
} // eof nameaspece AthRemoteExec
#endif // AthRemoteExecGrpc_GrpcClient_h
