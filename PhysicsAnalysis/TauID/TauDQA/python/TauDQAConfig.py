#
#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#

'''@file TauDQAConfig.py
@author N.Pettersson
@date 2022-06-16
@brief Main CA-based python configuration for TauDQA
'''

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

def PhysValTau_common_cfg(flags, **kwargs):
    acc = ComponentAccumulator()

    kwargs.setdefault("isMC", flags.Input.isMC)
    kwargs.setdefault("TauContainerName", "TauJets")

    from TauDQA.TauDQATools import (
        TauDQAPrimitiveTauSelectionToolCfg, TauDQANominalTauSelectionToolCfg,
        TauDQATauTruthMatchingToolCfg)
    kwargs.setdefault("NominalTauSelectionTool", acc.popToolsAndMerge(
        TauDQANominalTauSelectionToolCfg(flags)))
    kwargs.setdefault("PrimitiveTauSelectionTool", acc.popToolsAndMerge(
        TauDQAPrimitiveTauSelectionToolCfg(flags)))
    kwargs.setdefault("TauTruthMatchingTool", acc.popToolsAndMerge(
        TauDQATauTruthMatchingToolCfg(flags)))

    return acc, kwargs


def PhysValTauCfg(flags, **kwargs):
    acc, kwargs = PhysValTau_common_cfg(flags, **kwargs)
   
    from AthenaCommon.Constants import WARNING
    kwargs.setdefault("EnableLumi", False)
    kwargs.setdefault("OutputLevel", WARNING)
    kwargs.setdefault("DetailLevel", 10)

    tool = CompFactory.PhysValTau(name=kwargs["TauContainerName"], **kwargs)
    acc.setPrivateTools(tool)
    return acc

def PhysValTauAlgGMCfg(flags, name="PhysValTauGM", **kwargs):
    acc, kwargs = PhysValTau_common_cfg(flags, **kwargs)

    acc.addEventAlgo(CompFactory.PhysValTauGM(name+"_"+kwargs["TauContainerName"], **kwargs))
    return acc

def PhysValTauGMCfg(flags):
    acc = PhysValTauAlgGMCfg(flags, TauContainerName="TauJets")
    if flags.Tau.TauMuonRM_isAvailable:
       acc.merge(PhysValTauAlgGMCfg(flags, TauContainerName="TauJets_MuonRM"))
    if flags.Tau.TauEleRM_isAvailable:
       acc.merge(PhysValTauAlgGMCfg(flags, TauContainerName="TauJets_EleRM"))
    return acc
