# Core Alpaka Components

This package collects the Athena services and tools that provide Alpaka queues
to algorithms and tools that need to run operations on an accelerator device.

A single queue is shared by the whole job, or one queue is created per
concurrent event slot. The queues are exposed to the clients through a tool,
so that the way they are provided can be changed without affecting them.
