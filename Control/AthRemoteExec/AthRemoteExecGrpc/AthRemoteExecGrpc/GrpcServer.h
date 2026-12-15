/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef AthRemoteExecGrpc_GrpcServer_h
#define AthRemoteExecGrpc_GrpcServer_h


/**
 * @file Server.h
 * @brief Minimal RPC server; transport part of RemoteExecHiveEventLoopMgr.
 *
 * The interface for RPC server. Should be implemented using one of the RPC
 * frameworks (e.g. gRPC or Cap'n Proto) and be used by
 * RemoteExecHiveEventLoopMgr. (see Control/AthRemoteExec/AthRemoteExecCore).
 * Handler threads do as little as possible: validate the request, push a job
 * onto a bounded queue, and block on its future.
 **/

#include <AthRemoteExecWire/Protocol.h>
#include "AthRemoteExecWire/Timing.h"
#include "AthRemoteExecWire/Server.h"

#include <chrono>
#include <cstddef>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <vector>


namespace AthRemoteExec {
class GrpcServer : public AthRemoteExec::Server {
 public:

  GrpcServer();
  virtual ~GrpcServer();

  /// Sequences advertised by the ListSequences RemoteExec. Call before start().
  virtual void setMenu(std::vector<SequenceInfo> menu) override;

  /**
   * @brief Start listening.
   * @param address    interface to bind, e.g. "0.0.0.0"
   * @param port       TCP port; 0 lets the OS choose
   * @param queueLimit maximum queued jobs before requests are rejected with
   *                   Overloaded (backpressure instead of unbounded memory)
   * @param maxMessageBytes largest request or reply to accept. gRPC's own
   *                   default is 4 MB.
   * @param message    log sink, may be empty
   * @param threading  how requests are received; see Server::Threading
   * @return the bound port, or -1 if the server could not start
   */
  virtual int start(const std::string& address, int port, size_t queueLimit,
            int maxMessageBytes, Server::MessageFn message,
            const Server::Threading& threading) override;

  /**
   * @brief Take the next job, blocking until one arrives or the server stops.
   * @return false if the server is stopping and no job was returned.
   */
  virtual bool pop(std::unique_ptr<Server::Job>& job) override;

  /**
   * @brief Take the next job, waiting at most @c timeout for one.
   *
   * The MT loop manager needs this: while events are in flight it must come
   * back regularly to drain the scheduler and to check request deadlines, so it
   * cannot block here indefinitely.
   */
  virtual PopResult pop(std::unique_ptr<Server::Job>& job, std::chrono::milliseconds timeout) override;

  /// Stop accepting requests and fail every queued job with ShuttingDown,
  /// without waiting for gRPC to wind down. Idempotent.
  ///
  /// Split out from shutdown() because a caller that holds jobs of its own
  /// must answer them *before* gRPC is told to stop: Shutdown() blocks until
  /// every handler has returned, and a handler waiting on a promise nobody has
  /// fulfilled never returns.
  virtual void stopAccepting() override;

  /// stopAccepting(), then wind gRPC down and join the server thread.
  /// Idempotent; also called by the destructor.
  virtual void shutdown() override;

  /// Number of jobs currently waiting to be picked up.
  virtual size_t queueSize() const override;

  /// Phase table for the requests served so far; empty if none completed.
  /// See Timing.h for what it does and does not include.
  virtual std::string timingReport() const override;

 private:
  class Impl;
  std::unique_ptr<Impl> m_impl;
};

}  // namespace AthRemoteExec

#endif  // AthRemoteExecGrpc_GrpcServer_h

