/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXECMPI_MPICLIENT_H
#define ATHREMOTEEXECMPI_MPICLIENT_H
#include <AthRemoteExecWire/Client.h>

namespace AthRemoteExec {
class MPIClient : public AthRemoteExec::Client {
 public:
  /// @param target file with MPI port name
  /// @param timeoutSeconds timeout until the server announces the port (i.e. fills the fule named by target)
  /// @throw std::runtime_error if the MPI port cannot be read within the timeout
  /// @note If timeoutSeconds is zero or negative, the constructor will attempt to read the MPI port immediately.
  /// @note In typical situation, the server and client start would only roughly synchronize, so a non-zero timeout is   needed. It is on Clinet side because the Client initiates the connection.
  /// @note The timeout only affects the initial connection phase; subsequent operations are not affected by this timeout.
  explicit MPIClient(const std::string& target, double timeoutSeconds = 0);
  ~MPIClient();

  MPIClient(const MPIClient&) = delete;
  MPIClient& operator=(const MPIClient&) = delete;

  /// @see Client::execute
  virtual ExecuteReply execute(const ExecuteRequest& request) override;

  /// @see Client::listSequences
  virtual std::vector<SequenceInfo> listSequences(std::string* error = nullptr) override;

  /// @see Client::waitUntilReady (wait until listSequences deliver a response)
  virtual bool waitUntilReady(double timeoutSeconds) override;
private:
  // Keep MPI implementation details out of the public header.
  class Impl;
  std::unique_ptr<Impl> m_impl;
};
} // eof namespace AthRemoteExec
#endif // ATHREMOTEEXECMPI_MPICLIENT_H
