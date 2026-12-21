/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include <AthRemoteExecMPI/MPIClient.h>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <thread>

#include "MPICommon.h"
#include "MPIProtocol.h"

namespace AthRemoteExec {

class MPIClient::Impl {
public:
  explicit Impl(const std::string& target, double timeoutSeconds)
      : m_env(MPICommon::environment()) {
    std::string portName;
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::duration<double>(timeoutSeconds);
    do {
      std::ifstream input(target);
      if (std::getline(input, portName) && !portName.empty()) {
        break;
      }
      const auto now = std::chrono::steady_clock::now();
      if (now >= deadline) {
        break;
      }
      std::this_thread::sleep_for(std::min(std::chrono::duration<double>(0.1),
                                           std::chrono::duration<double>(deadline - now)));
    } while (true);
    if (portName.empty()) {
      throw std::runtime_error("Cannot read MPI port name from '" + target + "'");
    }

    auto local = MPICommon::localCommunicator();
    m_comm = MPICommon::connect(local, portName);
    try {
      MPICommon::send(m_comm, MPIProtocol::Hello, {});
    } catch (...) {
      m_comm = boost::mpi3::communicator{};
      throw;
    }
  }

  ~Impl() {
    if (!m_comm.is_empty()) {
      try {
        MPICommon::send(m_comm, MPIProtocol::Close, {});
      } catch (const std::exception& e) {
        std::cerr << "MPI client close failed: " << e.what() << '\n';
      }
      m_comm = boost::mpi3::communicator{};
    }
  }

  ExecuteReply execute(const ExecuteRequest& request) {
    std::lock_guard lock(m_mutex);
    checkUsable();
    MPICommon::send(m_comm, MPIProtocol::Execute, MPIProtocol::encode(request));
    return MPIProtocol::decode<ExecuteReply>(receiveReply());
  }

  std::vector<SequenceInfo> listSequences(std::string* error) {
    std::lock_guard lock(m_mutex);
    try {
      checkUsable();
      MPICommon::send(m_comm, MPIProtocol::Menu, {});
      auto menu = MPIProtocol::decode<std::vector<SequenceInfo>>(receiveReply());
      if (error) {
        error->clear();
      }
      return menu;
    } catch (const std::exception& e) {
      if (!error) {
        throw;
      }
      *error = e.what();
      return {};
    }
  }

  bool waitUntilReady(double timeoutSeconds) {
    std::lock_guard lock(m_mutex);
    checkUsable();

    MPICommon::send(m_comm, MPIProtocol::Menu, {});
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::duration<double>(timeoutSeconds);
    do {
      if (auto status = m_comm.iprobe(0, MPI_ANY_TAG)) {
        MPIProtocol::decode<std::vector<SequenceInfo>>(readResponse(*status));
        return true;
      }
      //Waiting while holding a lock
      //coverity[SLEEP]
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    } while (std::chrono::steady_clock::now() < deadline);
    // A late reply cannot be distinguished from a subsequent response.
    m_usable = false;
    return false;
  }

private:
  std::string receiveReply() {
    checkUsable();
    const auto status = m_comm.probe(0, MPI_ANY_TAG);
    return readResponse(status);
  }

  void checkUsable() const {
    if (!m_usable) {
      throw std::runtime_error("MPI connection is unusable after a timeout");
    }
  }

  std::string readResponse(const boost::mpi3::status& status) {
    std::string wire = MPICommon::receive(m_comm, status, -1);
    if (status.tag() == MPIProtocol::Error) {
      throw std::runtime_error("MPI server error: " + wire);
    }
    if (status.tag() != MPIProtocol::Reply) {
      m_usable = false;
      throw std::runtime_error("unexpected MPI response tag");
    }
    return wire;
  }

  std::shared_ptr<MPICommon::Environment> m_env;
  boost::mpi3::communicator m_comm;
  std::mutex m_mutex;
  bool m_usable = true;
};

MPIClient::MPIClient(const std::string& target, double timeoutSeconds)
    : m_impl(std::make_unique<Impl>(target, timeoutSeconds)) {}
MPIClient::~MPIClient() = default;

ExecuteReply MPIClient::execute(const ExecuteRequest& request) {
  return m_impl->execute(request);
}
std::vector<SequenceInfo> MPIClient::listSequences(std::string* error) {
  return m_impl->listSequences(error);
}
bool MPIClient::waitUntilReady(double timeoutSeconds) {
  return m_impl->waitUntilReady(timeoutSeconds);
}

}  // namespace AthRemoteExec
