/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include <AthRemoteExecMPI/MPIClient.h>
#include <AthRemoteExecMPI/MPIServer.h>
#include <mpi3/environment.hpp>
#include "TestTools/expect.h"

#include <chrono>
#include <future>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unistd.h>

using namespace std::chrono_literals;
using namespace AthRemoteExec;
namespace mpi3 = boost::mpi3;

namespace {
void server(const std::string& path, mpi3::communicator& world) {
  MPIServer server;
  server.setMenu({{"test", {{"input", "raw", "bytes"}}, {}}});
  VALUE(server.start(path, 0, 1, 1024,
                     [](Server::Level, const std::string& msg) {
                       std::cerr << msg << std::endl;
                     }, Server::Threading{.completionQueues = 2, .minPollers = 1, .maxPollers = 3})) EXPECTED(0);
  world.barrier();
  std::unique_ptr<Server::Job> job;
  VALUE(server.pop(job, 5s) == Server::PopResult::Job) EXPECTED(true);
  VALUE(job->request.sequence) EXPECTED("test");
  VALUE(job->request.requestId) EXPECTED(42);
  VALUE(job->request.eventId.eventNumber == 0) EXPECTED(true);
  VALUE(job->request.eventId.runNumber.has_value()) EXPECTED(false);
  VALUE(job->request.inputs.size()) EXPECTED(1U);
  VALUE(job->request.inputs[0].key) EXPECTED("input");
  VALUE(job->request.inputs[0].encoding) EXPECTED("raw");
  VALUE(job->request.inputs[0].schema) EXPECTED("bytes");
  VALUE(job->request.inputs[0].data) EXPECTED(std::string("a\0b", 3));
  std::cout << "MPI server: received expected request" << std::endl;
  ExecuteReply reply;
  reply.status = Status::Ok;
  reply.requestId = job->request.requestId;
  reply.outputs = job->request.inputs;
  job->reply.set_value(reply);
  VALUE(server.pop(job, 5s) == Server::PopResult::Job) EXPECTED(true);
  reply.outputs[0].data.assign(2048, 'x'); // this is oversized reply, should not be sent
  job->reply.set_value(reply);
  VALUE(server.pop(job, 5s) == Server::PopResult::Job) EXPECTED(true);
  job.reset();

  const auto deadline = std::chrono::steady_clock::now() + 5s;
  while (server.queueSize() != 1 && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(10ms);
  }
  VALUE(server.queueSize()) EXPECTED(1U);
  int signal = 1;
  world.send_n(&signal, 1, 1, 0);
  world.receive_n(&signal, 1, 1, 0);
  server.stopAccepting();
  VALUE(server.pop(job, 10ms) == Server::PopResult::Stopped) EXPECTED(true);
  world.barrier();
  server.shutdown();
  VALUE(access(path.c_str(), F_OK) != 0) EXPECTED(true);
  world.barrier();
}

void client(const std::string& path, mpi3::communicator& world) {
  world.barrier();
  const auto waitStart = std::chrono::steady_clock::now();
  bool missingPortRejected = false;
  try {
    MPIClient missing(path + "/missing", 0.05);
  } catch (const std::runtime_error&) {
    missingPortRejected = true;
  }
  VALUE(missingPortRejected) EXPECTED(true);
  VALUE(std::chrono::steady_clock::now() - waitStart >= 50ms) EXPECTED(true);
  {
    MPIClient client1(path);
    MPIClient client2(path);
    VALUE(client1.waitUntilReady(5)) EXPECTED(true);
    const auto menu = client1.listSequences();
    VALUE(menu.size()) EXPECTED(1U);
    VALUE(menu[0].name) EXPECTED("test");
    VALUE(menu[0].inputs.size()) EXPECTED(1U);
    VALUE(menu[0].inputs[0].schema) EXPECTED("bytes");
    std::cout << "MPI client: connected and received server menu" << std::endl;

    ExecuteRequest request;
    request.sequence = "test";
    request.requestId = 42;
    request.eventId.eventNumber = 0;
    request.inputs.push_back({"input", "raw", "bytes", std::string("a\0b", 3)});
    ExecuteRequest oversized = request;
    oversized.inputs[0].data.assign(2048, 'x');
    bool rejected = false;
    try {
     client1.execute(oversized);
    } catch (const std::runtime_error&) {
      rejected = true;
    }
    VALUE(rejected) EXPECTED(true);
    std::cout << "MPI client: correctly rejecting oversized request" << std::endl;

    const auto got = client1.execute(request);
    VALUE(got.status == Status::Ok) EXPECTED(true);
    VALUE(got.requestId) EXPECTED(42);
    VALUE(got.outputs.size()) EXPECTED(1U);
    VALUE(got.outputs[0].data) EXPECTED(request.inputs[0].data);
    std::cout << "MPI client: received expected reply" << std::endl;

    // next the server will try to respond with too big reply
    rejected = false;
    try {
     client1.execute(request);
    } catch (const std::runtime_error& err) {
      std::cerr << "Caught expected runtime issue: " << err.what() << std::endl;
      rejected = true;
    }
    VALUE(rejected) EXPECTED(true);

    // no response at all
    rejected = false;
    try {
     client1.execute(request);
    } catch (const std::runtime_error& err) {
      std::cerr << "Caught expected runtime issue: " << err.what() << std::endl;
      rejected = true;
    }
    VALUE(rejected) EXPECTED(true);
    std::cout << "MPI client: correctly handling no response" << std::endl;

    std::cout << "MPI client: starting pending request test" << std::endl;
    auto pending = std::async(std::launch::async, [&] { return client1.execute(request); });
    std::cout << "MPI client: sending pending request" << std::endl;
    int signal = 0;
    world.receive_n(&signal, 1, 0, 0);
    std::cout << "MPI client: waiting for signal from server" << std::endl;
    const auto overloaded = client2.execute(request);
    VALUE(overloaded.status == Status::Overloaded) EXPECTED(true);
    std::cout << "MPI client: received overloaded status" << std::endl;
    signal = 1;
    world.send_n(&signal, 1, 0, 0);
    VALUE(pending.wait_for(5s) == std::future_status::ready) EXPECTED(true);
    const auto pendingReply = pending.get();
    VALUE(pendingReply.status == Status::ShuttingDown) EXPECTED(true);
    std::cout << "MPI client: pending request received shutting down status" << std::endl;
    VALUE(client2.execute(request).status == Status::ShuttingDown) EXPECTED(true);
    std::cout << "MPI client: subsequent request received shutting down status" << std::endl;
    world.barrier();
  }
  world.barrier();
}
}

int main(int argc, char** argv) {
  mpi3::environment env{argc, argv, mpi3::thread_level::multiple};
  auto world = env.world();
  const int rank = world.rank();
  if (world.size() != 2 ||
      mpi3::environment::thread_support() != mpi3::thread_level::multiple) {
    std::cerr << "test requires two MPI ranks and MPI_THREAD_MULTIPLE\n";
    world.abort(1);
  }
  std::string path;
  try {
    if (rank == 0) {
      path = "/tmp/athremoteexec-mpi-" + std::to_string(getpid());
      const int pathSize = static_cast<int>(path.size());
      world.send_n(&pathSize, 1, 1, 0);
      world.send_n(path.data(), pathSize, 1, 1);
    } else {
      int pathSize = 0;
      world.receive_n(&pathSize, 1, 0, 0);
      VALUE(pathSize > 0) EXPECTED(true);
      path.resize(static_cast<size_t>(pathSize));
      world.receive_n(path.data(), pathSize, 0, 1);
    }
    if (rank == 0) {
      server(path, world);
    } else {
      client(path, world);
    }
  } catch (const std::exception& e) {
    std::cerr << "rank " << rank << ": " << e.what() << '\n';
    world.abort(1);
  }
}
