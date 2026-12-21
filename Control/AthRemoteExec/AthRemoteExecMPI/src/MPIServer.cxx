/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include <AthRemoteExecMPI/MPIServer.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <fstream>
#include <mpi3/communicator.hpp>
#include <mpi3/port.hpp>
#include <mutex>
#include <stdexcept>
#include <tuple>
#include <thread>
#include <utility>

#include "MPICommon.h"
#include "MPIProtocol.h"

namespace AthRemoteExec {

class MPIServer::Impl {
public:
  ~Impl() { shutdown(); }

  void setMenu(std::vector<SequenceInfo> menu) {
    std::lock_guard lock(m_mutex);
    m_menu = std::move(menu);
  }

  int start(const std::string& address, int, size_t queueLimit, int maxMessageBytes, MessageFn message) {
    m_message = std::move(message);
    if (m_started || m_stopping) {
      log(Level::Error, "MPI server cannot be started more than once");
      return -1;
    }
    if (address.empty()) {
      log(Level::Error, "MPI port file path must not be empty");
      return -1;
    }
    if (maxMessageBytes == 0) {
      log(Level::Error, "MPI maximum message size must not be zero");
      return -1;
    }
    if (maxMessageBytes < -1) {
      log(Level::Error, "MPI maximum message size must be -1 or positive");
      return -1;
    }
    m_queueLimit = queueLimit ? queueLimit : 1;
    m_maxMessageBytes = maxMessageBytes;
    try {
      m_env = MPICommon::environment();
      m_local = MPICommon::localCommunicator();
      m_port = std::make_unique<boost::mpi3::port>();
      m_portName = m_port->name().c_str();
      m_helper = boost::mpi3::communicator::spawn("athremoteexec_mpi_wake", 1);
      m_portFile = address;
      const std::string temporary = address + ".tmp";
      {
        std::ofstream out(temporary, std::ios::trunc);
        if (!(out << m_portName << '\n') || !out.flush()) {
          throw std::runtime_error(std::format("cannot write MPI port file '{}'", temporary));
        }
      }
      if (std::rename(temporary.c_str(), address.c_str()) != 0) {
        std::ignore = std::remove(temporary.c_str());
        throw std::runtime_error(std::format("cannot publish MPI port file '{}'", address));
      }
      m_listener = std::thread(&Impl::listen, this);
      m_started = true;
      log(Level::Info, std::format("MPI port published in {}", address));
      return 0;
    } catch (const std::exception& e) {
      log(Level::Error, e.what());
      stopHelper(false);
      cleanup();
      return -1;
    }
  }

  bool pop(std::unique_ptr<Job>& job) {
    std::unique_lock lock(m_mutex);
    m_jobAvailable.wait(lock, [this] { return m_stopping || !m_queue.empty(); });
    if (m_queue.empty()) {
      return false;
    }
    job = std::move(m_queue.front());
    m_queue.pop_front();
    return true;
  }

  PopResult pop(std::unique_ptr<Job>& job, std::chrono::milliseconds timeout) {
    std::unique_lock lock(m_mutex);
    m_jobAvailable.wait_for(lock, timeout, [this] { return m_stopping || !m_queue.empty(); });
    if (!m_queue.empty()) {
      job = std::move(m_queue.front());
      m_queue.pop_front();
      return PopResult::Job;
    }
    return m_stopping ? PopResult::Stopped : PopResult::Timeout;
  }

  void stopAccepting() {
    std::deque<std::unique_ptr<Job>> pending;
    {
      std::lock_guard lock(m_mutex);
      if (m_stopping) {
        return;
      }
      m_stopping = true;
      pending.swap(m_queue);
    }
    m_jobAvailable.notify_all();
    for (auto& job : pending) {
      ExecuteReply reply;
      reply.status = Status::ShuttingDown;
      reply.diagnostics = "server is shutting down";
      reply.requestId = job->request.requestId;
      job->reply.set_value(std::move(reply));
    }
  }

  void shutdown() {
    std::lock_guard shutdownLock(m_shutdownMutex);
    stopAccepting();
    if (!m_started) {
      return;
    }
    m_shutdown = true;
    stopHelper(!m_listenerFailed);
    if (m_listener.joinable()) {
      m_listener.join();
    }
    for (Worker& worker : m_workers) {
      worker.thread.join();
    }
    m_workers.clear();
    cleanup();
    m_started = false;
  }

  size_t queueSize() const {
    std::lock_guard lock(m_mutex);
    return m_queue.size();
  }
  std::string timingReport() const { return m_timing.report(); }

private:
  void stopHelper(bool wake) {
    if (m_helper.is_empty()) {
      return;
    }
    try {
      const int command = wake ? 1 : 0;
      m_helper.send_n(&command, 1, 0, 0);
      if (wake) {
        m_helper.send_n(m_portName.data(), m_portName.size(), 0, 1);
      }
      int result = 0;
      m_helper.receive_n(&result, 1, 0, 0);
      if (result != 0) {
        throw std::runtime_error("MPI wake helper reported failure");
      }
      m_helper = boost::mpi3::communicator{};
    } catch (const std::exception& e) {
      log(Level::Error, std::format("MPI wake helper failed: {}", e.what()));
    }
  }

  void log(Level level, const std::string& text) const {
    if (m_message) {
      m_message(level, text);
    }
  }

  void cleanup() {
    if (!m_portFile.empty()) {
      std::ifstream input(m_portFile);
      std::string current;
      if (std::getline(input, current) && current == m_portName) {
        if (std::remove(m_portFile.c_str()) != 0) {
          log(Level::Warning, std::format("cannot remove MPI port file {}", m_portFile));
        }
      }
      m_portFile.clear();
    }
    m_port.reset();
    m_portName.clear();
    m_local = boost::mpi3::communicator{};
    m_env.reset();
  }

  void listen() {
    try {
      while (true) {
        auto comm = m_local.accept(*m_port);
        auto status = comm.iprobe(0, MPI_ANY_TAG);
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!status && std::chrono::steady_clock::now() < deadline) {
          status = comm.iprobe(0, MPI_ANY_TAG);
          if (!status) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
          }
        }
        if (!status) {
          log(Level::Warning, "MPI connection handshake timed out");
          continue;
        }
        try {
          MPICommon::receive(comm, *status, 0);
        } catch (const std::exception& e) {
          log(Level::Warning, std::format("invalid MPI handshake: {}", e.what()));
          continue;
        }
        if (status->tag() == MPIProtocol::Wake) {
          if (m_shutdown) {
            break;
          }
          log(Level::Warning, "unexpected MPI wake request");
          continue;
        }
        if (status->tag() != MPIProtocol::Hello) {
          log(Level::Warning, "invalid MPI connection handshake");
          continue;
        }
        for (auto it = m_workers.begin(); it != m_workers.end();) {
          if (*it->done) {
            it->thread.join();
            it = m_workers.erase(it);
          } else {
            ++it;
          }
        }
        auto done = std::make_shared<std::atomic<bool>>(false);
        m_workers.push_back({std::thread{}, done});
        try {
          m_workers.back().thread = std::thread([this, comm = std::move(comm), done = std::move(done)]() mutable {
            serve(comm);
            *done = true;
          });
        } catch (...) {
          m_workers.pop_back();
          throw;
        }
      }
    } catch (const std::exception& e) {
      log(Level::Error, std::format("MPI listener failed: {}", e.what()));
      m_listenerFailed = true;
      stopAccepting();
    }
  }

  void serve(boost::mpi3::communicator& comm) {
    try {
      while (!m_shutdown) {
        const auto status = comm.iprobe(0, MPI_ANY_TAG);
        if (!status) {
          std::this_thread::sleep_for(std::chrono::milliseconds(10));
          continue;
        }
        const int count = status->count<char>();
        if (count < 0 || (m_maxMessageBytes >= 0 && count > m_maxMessageBytes)) {
          MPICommon::discard(comm, *status);
          sendError(comm, "request exceeds the configured size limit");
          continue;
        }
        std::string wire = MPICommon::receive(comm, *status, m_maxMessageBytes);
        if (status->tag() == MPIProtocol::Close) {
          break;
        }
        try {
          if (status->tag() == MPIProtocol::Menu) {
            std::vector<SequenceInfo> menu;
            {
              std::lock_guard lock(m_mutex);
              menu = m_menu;
            }
            sendReply(comm, MPIProtocol::encode(menu));
          } else if (status->tag() == MPIProtocol::Execute) {
            execute(comm, std::move(wire));
          } else {
            sendError(comm, "unknown request tag");
          }
        } catch (const boost::archive::archive_exception& e) {
          sendError(comm, std::format("invalid archive: {}", e.what()));
        }
      }
    } catch (const std::exception& e) {
      log(Level::Error, std::format("MPI client handler failed: {}", e.what()));
    }
  }

  void sendReply(boost::mpi3::communicator& comm, const std::string& wire) {
    if (m_maxMessageBytes >= 0 && wire.size() > static_cast<size_t>(m_maxMessageBytes)) {
      sendError(comm, "reply exceeds the configured size limit");
      return;
    }
    MPICommon::send(comm, MPIProtocol::Reply, wire);
  }

  void sendError(boost::mpi3::communicator& comm, std::string_view message) {
    const size_t size =
        m_maxMessageBytes < 0 ? message.size() : std::min(message.size(), static_cast<size_t>(m_maxMessageBytes));
    MPICommon::send(comm, MPIProtocol::Error, message.substr(0, size));
  }

  void execute(boost::mpi3::communicator& comm, std::string&& wire) {
    auto timing = std::make_shared<RequestTiming>();
    timing->handlerEntry = RequestTiming::Clock::now();
    auto job = std::make_unique<Job>();
    job->request = MPIProtocol::decode<ExecuteRequest>(std::move(wire));
    job->timing = timing;
    timing->converted = RequestTiming::Clock::now();
    auto future = job->reply.get_future();
    ExecuteReply reply;
    bool queued = false;
    {
      std::lock_guard lock(m_mutex);
      reply.requestId = job->request.requestId;
      if (m_stopping) {
        reply.status = Status::ShuttingDown;
        reply.diagnostics = "server is shutting down";
      } else if (m_queue.size() >= m_queueLimit) {
        reply.status = Status::Overloaded;
        reply.diagnostics = "request queue is full";
      } else {
        m_queue.push_back(std::move(job));
        queued = true;
      }
    }
    if (!queued) {
      sendReply(comm, MPIProtocol::encode(reply));
      return;
    }
    m_jobAvailable.notify_one();
    while (future.wait_for(std::chrono::milliseconds(10)) != std::future_status::ready) {
      if (m_shutdown) {
        reply.status = Status::ShuttingDown;
        reply.diagnostics = "server is shutting down";
        sendReply(comm, MPIProtocol::encode(reply));
        return;
      }
    }
    try {
      reply = future.get();
    } catch (const std::future_error& e) {
      sendError(comm, std::format("request did not produce a reply: {}", e.what()));
      return;
    }
    sendReply(comm, MPIProtocol::encode(reply));
    timing->handlerExit = RequestTiming::Clock::now();
    m_timing.add(*timing);
  }

  mutable std::mutex m_mutex;
  std::mutex m_shutdownMutex;
  std::condition_variable m_jobAvailable;
  std::deque<std::unique_ptr<Job>> m_queue;
  std::vector<SequenceInfo> m_menu;
  size_t m_queueLimit = 1;
  int m_maxMessageBytes = -1;
  bool m_stopping = false;
  bool m_started = false;
  std::atomic<bool> m_shutdown{false};
  std::atomic<bool> m_listenerFailed{false};
  MessageFn m_message;
  TimingAccumulator m_timing;
  std::shared_ptr<MPICommon::Environment> m_env;
  boost::mpi3::communicator m_local;
  boost::mpi3::communicator m_helper;
  std::unique_ptr<boost::mpi3::port> m_port;
  std::string m_portName;
  std::string m_portFile;
  std::thread m_listener;
  struct Worker {
    std::thread thread;
    std::shared_ptr<std::atomic<bool>> done;
  };
  std::vector<Worker> m_workers;
};

MPIServer::MPIServer() : m_impl(std::make_unique<Impl>()) {}
MPIServer::~MPIServer() = default;
void MPIServer::setMenu(std::vector<SequenceInfo> menu) {
  m_impl->setMenu(std::move(menu));
}
int MPIServer::start(const std::string& address, int port, size_t queueLimit, int maxMessageBytes,
                     MessageFn message, const Threading&) {
  return m_impl->start(address, port, queueLimit, maxMessageBytes, std::move(message));
}
bool MPIServer::pop(std::unique_ptr<Job>& job) {
  return m_impl->pop(job);
}
MPIServer::PopResult MPIServer::pop(std::unique_ptr<Job>& job, std::chrono::milliseconds timeout) {
  return m_impl->pop(job, timeout);
}
void MPIServer::stopAccepting() {
  m_impl->stopAccepting();
}
void MPIServer::shutdown() {
  m_impl->shutdown();
}
size_t MPIServer::queueSize() const {
  return m_impl->queueSize();
}
std::string MPIServer::timingReport() const {
  return m_impl->timingReport();
}

}  // namespace AthRemoteExec
