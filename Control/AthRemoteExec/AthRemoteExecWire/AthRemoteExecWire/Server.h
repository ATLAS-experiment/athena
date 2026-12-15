/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECWIRE_REMOTEEXECSERVER_H
#define ATHREMOTEEXECWIRE_REMOTEEXECSERVER_H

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

#include <chrono>
#include <cstddef>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <vector>

#include "Timing.h"

namespace AthRemoteExec {

class Server {
 public:
  /// One unit of work handed from a handler thread to the event loop.
  struct Job {
    ExecuteRequest request;
    std::promise<ExecuteReply> reply;
    std::shared_ptr<RequestTiming> timing;
  };

  /// Severity levels, matching MSG::Level so the funnel can forward them.
  enum class Level : int { Debug = 2, Info = 3, Warning = 4, Error = 6 };

  /// Log sink, called from arbitrary threads; the implementation must be
  /// thread-safe.
  using MessageFn = std::function<void(Level, const std::string&)>;

  /// How the RPC framework receives requests. 0 keeps the framework's own
  /// default. gRPC's synchronous server defaults to one completion queue with
  /// at most two polling threads, which reads and parses every request in
  /// turn; with large payloads that caps the request rate.
  struct Threading {
    int completionQueues = 0;  ///< independent receive queues
    int minPollers = 0;        ///< polling threads kept per queue
    int maxPollers = 0;        ///< polling threads allowed per queue
  };

  /// Outcome of a bounded wait for work.
  enum class PopResult {
    Job,      ///< a job was handed over
    Timeout,  ///< nothing arrived within the timeout
    Stopped   ///< the server is shutting down and no more jobs will come
  };

  Server() = default;
  virtual ~Server() = default;

  /// Sequences advertised by the ListSequences RemoteExec. Call before start().
  virtual void setMenu(std::vector<SequenceInfo> menu) = 0;

  /**
   * @brief Start listening.
   * @param address    interface to bind, e.g. "0.0.0.0"
   * @param port       TCP port; 0 lets the OS choose
   * @param queueLimit maximum queued jobs before requests are rejected with
   *                   Overloaded (backpressure instead of unbounded memory)
   * @param maxMessageBytes largest request or reply to accept. gRPC's own
   *                   default is 4 MB.
   * @param message    log sink, may be empty
   * @param threading  how requests are received; see Threading
   * @return the bound port, or -1 if the server could not start
   */
  virtual int start(const std::string& address, int port, size_t queueLimit,
                    int maxMessageBytes, MessageFn message,
                    const Threading& threading) = 0;

  /**
   * @brief Take the next job, blocking until one arrives or the server stops.
   * @return false if the server is stopping and no job was returned.
   */
  virtual bool pop(std::unique_ptr<Job>& job) = 0;

  /**
   * @brief Take the next job, waiting at most @c timeout for one.
   *
   * The MT loop manager needs this: while events are in flight it must come
   * back regularly to drain the scheduler and to check request deadlines, so it
   * cannot block here indefinitely.
   */
  virtual PopResult pop(std::unique_ptr<Job>& job, std::chrono::milliseconds timeout) = 0;

  /// Stop accepting requests and fail every queued job with ShuttingDown,
  /// without waiting for gRPC to wind down. Idempotent.
  ///
  /// Split out from shutdown() because a caller that holds jobs of its own
  /// must answer them *before* gRPC is told to stop: Shutdown() blocks until
  /// every handler has returned, and a handler waiting on a promise nobody has
  /// fulfilled never returns.
  virtual void stopAccepting() = 0;

  /// stopAccepting(), then wind gRPC down and join the server thread.
  /// Idempotent; also called by the destructor.
  virtual void shutdown() = 0;

  /// Number of jobs currently waiting to be picked up.
  virtual size_t queueSize() const = 0;

  /// Phase table for the requests served so far; empty if none completed.
  /// See Timing.h for what it does and does not include.
  virtual std::string timingReport() const = 0;
};

}  // namespace AthRemoteExec

#endif  // ATHREMOTEEXECWIRE_REMOTEEXECSERVER_H
