# Core Alpaka Interfaces

This package collects the interface definitions and the CMake helper code
needed to use the Alpaka backend in Athena.

The interfaces give algorithms and tools access to Alpaka queue handles for
asynchronous execution on an accelerator device. The CMake module holds the
Alpaka specific configuration of the project and is what client packages
include to set up their Alpaka dependencies.
