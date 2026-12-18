/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECMPI_MPICOMMON_H
#define ATHREMOTEEXECMPI_MPICOMMON_H

#include <memory>
#include <mpi3/communicator.hpp>
#include <mpi3/status.hpp>
#include <string>
#include <string_view>

/// Shared helpers for MPI initialization and communication.
namespace AthRemoteExec::MPICommon {

/// Helper class to manage the MPI environment.
class Environment;

/// Return the process-wide MPI environment, initialized on first use and kept
/// alive until eof of the process.
std::shared_ptr<Environment> environment();

/// Duplicate the process-local MPI communicator for transport setup.
boost::mpi3::communicator localCommunicator();

/// Connect a local communicator to the MPI port named by portName.
/// Returns a new communicator connected to the other/remote side.
boost::mpi3::communicator connect(boost::mpi3::communicator& local, const std::string& portName);

/// Send data via communicator with the supplied tag.
/// The intention for the tag is to be one of the predefined application tags from MPIProtocol
/// these can be used to ID or manage state of the communication.
void send(boost::mpi3::communicator& comm, int tag, std::string_view data);

/// Receive data described by status, rejecting messages larger than maxBytes.
/// i.e. the status contains information about the incoming message, such as the size.
/// A negative maxBytes disables the size limit.
std::string receive(boost::mpi3::communicator& comm, const boost::mpi3::status& status, int maxBytes);

/// Discard a received message, handling MPI truncated-message reports.
void discard(boost::mpi3::communicator& comm, const boost::mpi3::status& status);

}  // namespace AthRemoteExec::MPICommon
#endif