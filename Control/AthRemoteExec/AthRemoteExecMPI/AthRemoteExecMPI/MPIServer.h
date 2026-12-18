/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECMPI_MPISERVER_H
#define ATHREMOTEEXECMPI_MPISERVER_H


/**
 * @file Server.h
 * @brief Minimal MPI server; transport part of RemoteExecHiveEventLoopMgr.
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
class MPIServer : public AthRemoteExec::Server {
 public:

  MPIServer();
  virtual ~MPIServer();

  /// @see Server::setMenu
  virtual void setMenu(std::vector<SequenceInfo> menu) override;

  /**
   * @brief Start listening.
   * @param address    MPI port name file
   * @param port       ignored
   * @param threading  ignored; these settings apply to gRPC
   * @see Server::start  * rest as documented in base class.
   */
  virtual int start(const std::string& address, int port, size_t queueLimit,
            int maxMessageBytes, Server::MessageFn message,
            const Server::Threading& threading) override;

  /**
   * @see Server::pop
   */
  virtual bool pop(std::unique_ptr<Server::Job>& job) override;

  /**
   * @see Server::pop
   */
  virtual PopResult pop(std::unique_ptr<Server::Job>& job, std::chrono::milliseconds timeout) override;

  /// @see Server::stopAccepting
  virtual void stopAccepting() override;

  /// @see Server::shutdown
  virtual void shutdown() override;

  /// @see Server::queueSize
  virtual size_t queueSize() const override;

  /// @see Server::timingReport
  virtual std::string timingReport() const override;

 private:
  class Impl;
  std::unique_ptr<Impl> m_impl;
};

}  // namespace AthRemoteExec

#endif  // ATHREMOTEEXECMPI_MPISERVER_H

