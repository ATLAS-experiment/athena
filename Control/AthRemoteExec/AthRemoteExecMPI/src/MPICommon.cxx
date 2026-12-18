/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MPICommon.h"

#include <limits>
#include <mpi3/environment.hpp>
#include <mpi3/port.hpp>
#include <stdexcept>
#include <system_error>

namespace AthRemoteExec::MPICommon {

class Environment {
public:
  Environment() {
    if (boost::mpi3::finalized()) {
      throw std::runtime_error("MPI has already been finalized");
    }
    if (boost::mpi3::initialized()) {
      if (boost::mpi3::thread_support() != boost::mpi3::thread_level::multiple) {
        throw std::runtime_error("MPI_THREAD_MULTIPLE is required but unavailable");
      }
    } else {
      m_owned = std::make_unique<boost::mpi3::environment>(boost::mpi3::thread_level::multiple);
      if (boost::mpi3::environment::thread_support() != boost::mpi3::thread_level::multiple) {
        m_owned.reset();
        throw std::runtime_error("MPI_THREAD_MULTIPLE is required but unavailable");
      }
    }
  }

private:
  std::unique_ptr<boost::mpi3::environment> m_owned;
};

std::shared_ptr<Environment> environment() {
  static const auto env = std::make_shared<Environment>();
  return env;
}

boost::mpi3::communicator localCommunicator() {
  return boost::mpi3::environment::self().duplicate();
}

boost::mpi3::communicator connect(boost::mpi3::communicator& local, const std::string& portName) {
  boost::mpi3::port remotePort{portName};
  try {
    boost::mpi3::communicator comm = local.connect(remotePort);
    // This port name belongs to the remote server, so do not close it here.
    remotePort.name_.clear();
    return comm;
  } catch (...) {
    remotePort.name_.clear();
    throw;
  }
}

void send(boost::mpi3::communicator& comm, int tag, std::string_view data) {
  if (data.size() > static_cast<size_t>(std::numeric_limits<int>::max())) {
    throw std::runtime_error("MPI message exceeds the MPI count limit");
  }
  comm.send_n(data.data(), data.size(), 0, tag);
}

std::string receive(boost::mpi3::communicator& comm, const boost::mpi3::status& status, int maxBytes) {
  const int count = status.count<char>(); // count how many chars are in the incoming message
  if (count < 0 || (maxBytes >= 0 && count > maxBytes)) {
    throw std::runtime_error(std::format("MPI message exceeds the configured size limit {} > {}", count, maxBytes));
  }
  std::string data;
  data.resize_and_overwrite(static_cast<size_t>(count), [&status, &comm](char* buffer, size_t size) {
    comm.receive_n(buffer, size, status.source(), status.tag());
    return size;
  });
  return data;
}

void discard(boost::mpi3::communicator& comm, const boost::mpi3::status& status) {
  char emptyBuffer = '\0';
  try {
    comm.receive_n(&emptyBuffer, 0, status.source(), status.tag());
  } catch (const std::system_error& error) {
    if (error.code() != boost::mpi3::error::truncated_message) {
      throw;
    }
  }
}

}  // namespace AthRemoteExec::MPICommon
