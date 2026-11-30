#!/usr/bin/env athena.py
#
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Simple ComponentAccumulator configuration for running
# AlpakaExampleAlg

from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthDeviceComps.DeviceConfigFlags import DeviceBackend
from AthDeviceComps.AthDeviceCompsConfig import MemoryResourcesToolCfg
from AthAlpakaComps.AthAlpakaCompsConfig import QueueToolCfg

import sys


def AlpakaExampleAlgCfg(flags, name="AlpakaExampleAlg", **kwargs):
    '''Configure the example algorithm for running on an Alpaka device.
    '''
    # Create an accumulator to hold the configuration.
    result = ComponentAccumulator()

    # Pass the Alpaka queue tool, and the memory resources tool of the
    # selected device backend, to the algorithm.
    if "QueueTool" not in kwargs:
        kwargs["QueueTool"] = result.popToolsAndMerge(QueueToolCfg(flags))
    if "MemoryResourcesTool" not in kwargs:
        kwargs["MemoryResourcesTool"] = result.popToolsAndMerge(MemoryResourcesToolCfg(flags))
    kwargs.setdefault('NElements', 10000)

    alg = CompFactory.AlpakaExampleAlg(name, **kwargs)
    result.addEventAlgo(alg)

    return result


if __name__ == '__main__':

    # Set up the job's flags.
    flags = initConfigFlags()
    flags.Exec.MaxEvents = 10
    flags.Input.Files = []
    flags.Concurrency.NumThreads = 1
    # The device backend must match the Alpaka backend that the code was
    # built for. The offline build uses the CPU one. For GPU builds override
    # it, e.g. with "Device.Backend=DeviceBackend.AlpakaNVIDIA".
    flags.Device.Backend = DeviceBackend.AlpakaCPU

    flags.fillFromArgs()
    flags.lock()

    # Set up the main services.
    acc = MainServicesCfg(flags)

    # Set up the example algorithm.
    acc.merge(AlpakaExampleAlgCfg(flags))

    # Run the configuration.
    sys.exit(acc.run().isFailure())
