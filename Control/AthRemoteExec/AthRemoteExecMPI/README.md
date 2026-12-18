# AthRemoteExecMPI

`AthRemoteExecMPI` implements the `AthRemoteExecWire` client and server
interfaces with Boost.MPI3 (`bmpi3`) and Boost.Serialization. It does not use
gRPC. Requests, replies, and menu discovery are serialized as Boost binary
archives, so both peers need compatible builds and Boost archive versions.

The server publishes its MPI port name in the address file passed to
`MPIServer::start`; clients pass that file path to `MPIClient`. The server
spawns `athremoteexec_mpi_wake` to wake its listener during shutdown.

## Runtime requirements

- MPI must provide `MPI_THREAD_MULTIPLE`.
- The MPI launcher must support dynamic process spawning and MPI connections.
- `athremoteexec_mpi_wake` must be available on `PATH`.
- The server and clients must be able to access the address file.

## Using the transport in AthRemoteExecCore

Set `Transport="mpi"` on both `RemoteExecHiveEventLoopMgr` and `RequestAlg`.
Set the server's `PortFile` to a shared path and the client's `Target` to the
same path. `Address` and `Port` are used only by gRPC. Both components default
to `Transport="grpc"`.

The client waits for the port file for up to `ReadyTimeout` seconds. MPI
connection setup is synchronous and is not covered by that timeout; the timeout
also applies to menu discovery after connecting. Run both jobs under an MPI
launcher that supports connections between them (for example, in the same MPI
job with Open MPI). When the transport initializes MPI itself, it finalizes MPI
after the last MPI client or server is destroyed. MPI cannot then be restarted
in the same process.

## Round-trip test

From the configured build directory, run:

```sh
ctest -V -R MPIRoundTripRun
```

The test starts two MPI ranks, runs the server on rank 0 and client on rank 1,
then checks binary payload transfer, queue limits, and shutdown. Its temporary
port file is created in `/tmp`, which must be shared by both ranks.
