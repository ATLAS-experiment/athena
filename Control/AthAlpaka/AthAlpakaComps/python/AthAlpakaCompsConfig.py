# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Framework import(s).
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator

# Local import(s).
from AthAlpakaComps.AlpakaConfigFlags import AlpakaQueue


# ============================================================
# Queue services and tools
# ============================================================

def SingleQueueSvcCfg(flags, **kwargs):
    '''Service providing a single job-wide Alpaka queue'''
    result = ComponentAccumulator()
    if flags.hasCategory('Alpaka') and flags.hasFlag('Alpaka.DeviceID'):
        kwargs.setdefault('DeviceID', flags.Alpaka.DeviceID)
    result.addService(CompFactory.AthAlpaka.SingleQueueSvc(**kwargs), primary=True)
    return result


def SingleQueueToolCfg(flags, name='AlpakaSingleQueueTool', **kwargs):
    '''Tool providing a single job-wide Alpaka queue (adapted from SingleQueueSvc)'''
    result = ComponentAccumulator()
    queueSvc = result.getPrimaryAndMerge(SingleQueueSvcCfg(flags))
    kwargs.setdefault('QueueSvc', queueSvc)
    result.setPrivateTools(CompFactory.AthAlpaka.QueueSvcAdaptorTool(name, **kwargs))
    return result


def PerEventQueueSvcCfg(flags, **kwargs):
    '''Service providing one Alpaka queue per event slot'''
    result = ComponentAccumulator()
    if flags.hasCategory('Alpaka') and flags.hasFlag('Alpaka.DeviceID'):
        kwargs.setdefault('DeviceID', flags.Alpaka.DeviceID)
    result.addService(CompFactory.AthAlpaka.PerEventQueueSvc(**kwargs), primary=True)
    return result


def PerEventQueueToolCfg(flags, name='AlpakaPerEventQueueTool', **kwargs):
    '''Tool providing one Alpaka queue per event slot (adapted from PerEventQueueSvc)'''
    result = ComponentAccumulator()
    queueSvc = result.getPrimaryAndMerge(PerEventQueueSvcCfg(flags))
    kwargs.setdefault('QueueSvc', queueSvc)
    result.setPrivateTools(CompFactory.AthAlpaka.QueueSvcAdaptorTool(name, **kwargs))
    return result


def QueueToolCfg(flags, **kwargs):
    '''Default Alpaka queue provider tool to use'''
    if flags.hasCategory('Alpaka') and flags.hasFlag('Alpaka.Queue'):
        if flags.Alpaka.Queue == AlpakaQueue.Single:
            return SingleQueueToolCfg(flags, **kwargs)
        elif flags.Alpaka.Queue == AlpakaQueue.PerEvent:
            return PerEventQueueToolCfg(flags, **kwargs)
        else:
            raise ValueError(f"Unknown Alpaka.Queue value: {flags.Alpaka.Queue}")
    return PerEventQueueToolCfg(flags, **kwargs)
