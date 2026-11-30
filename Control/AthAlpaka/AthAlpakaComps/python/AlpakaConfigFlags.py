# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Project import(s).
from AthenaConfiguration.AthConfigFlags import AthConfigFlags
from AthenaConfiguration.Enums import FlagEnum


class AlpakaQueue(FlagEnum):
    '''Enum for the strategy to select/provide an Alpaka queue to algorithms/tools
    that need to run operations on an accelerator device.
    '''
    # Use a single queue for the entire job, for all components.
    Single = 'Single'
    # Use one queue per event/slot.
    PerEvent = 'PerEvent'


def createAlpakaConfigFlags():
    '''Function to create the flags for using Alpaka devices in Athena
    '''

    # Create the flags container.
    result = AthConfigFlags()

    # Queue selection strategy.
    result.addFlag('Alpaka.Queue', AlpakaQueue.PerEvent, type=AlpakaQueue,
                   help='Strategy for selecting/providing an Alpaka queue')

    # Default device ID (-1 selects runtime default).
    result.addFlag('Alpaka.DeviceID', -1,
                   help='Default hardware device ID (-1 for runtime default)')

    # Return the container.
    return result
