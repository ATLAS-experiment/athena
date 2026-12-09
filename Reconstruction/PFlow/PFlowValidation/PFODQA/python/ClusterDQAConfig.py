#
#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#

'''@file InDetPhysValMonitoringConfig.py
@author N.Pettersson
@date 2022-07-08
@brief Main CA-based python configuration for ClusterDQACfg
'''

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

def PhysValClusterToolCfg(name, container, flags, **kwargs):
    acc = ComponentAccumulator()

    from AthenaCommon.Constants import INFO
    kwargs.setdefault("OutputLevel", INFO)
    kwargs.setdefault("DetailLevel", 10)
    kwargs.setdefault("EnableLumi", False)
    kwargs.setdefault("ClusterContainerName", container)

    tool = CompFactory.PhysValCluster(name, **kwargs)
    acc.setPrivateTools(tool)
    return acc

def PhysValClusterCfg(flags):
    acc = ComponentAccumulator()

    tools = [ acc.popToolsAndMerge(PhysValClusterToolCfg("PhysValCluster_LC", "CaloCalTopoClusters", flags)) ]
    tools += [ acc.popToolsAndMerge(PhysValClusterToolCfg("PhysValCluster_origin", "LCOriginTopoClusters", flags)) ]
    acc.setPrivateTools(tools)
    return acc


def PhysValClusterGMAlgCfg(flags, name="PhysValClusterGM", **kwargs):
    acc = ComponentAccumulator()
    kwargs.setdefault("ClusterContainerName", "CaloCalTopoClusters")
    acc.addEventAlgo(CompFactory.PhysValClusterGM(
        name+"_"+kwargs["ClusterContainerName"], **kwargs))
    return acc

def PhysValClusterGMCfg(flags):
    acc = PhysValClusterGMAlgCfg(flags, ClusterContainerName="CaloCalTopoClusters")
    acc.merge(PhysValClusterGMAlgCfg(flags, ClusterContainerName="LCOriginTopoClusters"))
    return acc
