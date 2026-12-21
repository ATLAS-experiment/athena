/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include <iostream>
#include <mpi.h>
#include <mpi3/environment.hpp>
#include <mpi3/port.hpp>
#include <stdexcept>
#include <string>
#include "MPIProtocol.h"

#include "CxxUtils/checker_macros.h"

namespace mpi3 = boost::mpi3;
// This is helper executable for the following situation.
// The main server process waits for incoming connections and cannot stop while it is waiting.
// This helper executable is spawned to connect to it when needed, allowing the server to wake up and shut down gracefully.
// The server waits for connections and cannot stop while it is waiting.
// This helper connects to the server when asked, so the server can wake up
// and shut down.
namespace {
// need this class to be able to call the protected constructor of mpi3::communicator
class ParentCommunicator final : public mpi3::communicator {
 public:
  explicit ParentCommunicator(MPI_Comm comm) : mpi3::communicator(comm) {}
};
}  // namespace

//coverity[UNCAUGHT_EXCEPT]
int main ATLAS_NOT_REENTRANT () {
  MPI_Comm parentHandle = MPI_COMM_NULL ;
  mpi3::environment env{mpi3::thread_level::multiple};
  if (MPI_Comm_get_parent(&parentHandle) != MPI_SUCCESS ||
      parentHandle == MPI_COMM_NULL) {
    std::cerr << "MPI wake helper must be spawned by MPIServer\n";
    return 1;
  }
  if (MPI_Comm_set_errhandler(parentHandle, MPI_ERRORS_RETURN) != MPI_SUCCESS) {
    std::cerr << "cannot set MPI wake helper error handler\n";
    return 1;
  }
  ParentCommunicator parent{parentHandle};

  int result = 0;
  try {
    int wake = 0;
    parent.receive_n(&wake, 1, 0, 0);
    if (wake) {
      const auto status = parent.probe(0, 1);
      const int count = status.count<char>();
      if (count <= 0) {
        throw std::runtime_error("server did not send the MPI port name");
      }
      std::string portName(static_cast<size_t>(count), '\0');
      parent.receive_n(portName.data(), count, 0, 1);

      mpi3::communicator local = env.self().duplicate();
      mpi3::port remotePort{std::move(portName)};
      mpi3::communicator comm;
      try {
        comm = local.connect(remotePort);
        remotePort.name_.clear();
      } catch (...) {
        remotePort.name_.clear();
        throw;
      }
      comm.send_n("", 0, 0, AthRemoteExec::MPIProtocol::Wake);
      comm = mpi3::communicator{};
    }
  } catch (const std::exception& e) {
    std::cerr << "MPI wake helper failed: " << e.what() << '\n';
    result = 1;
  }
  parent.send_n(&result, 1, 0, 0);
  return result;
}
