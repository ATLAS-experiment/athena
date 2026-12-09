#
#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#

'''@file DiTauDQAConfig.py
@author N.Pettersson
@author A.DeMaria
@brief Main CA-based python configuration for DiTauDQA
'''

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

def PhysValDiTau_common_cfg(flags, **kwargs):
    acc = ComponentAccumulator()

    kwargs.setdefault("DiTauContainerName", "DiTauJetsLowPt")

    from DiTauDQA.DiTauDQATools import (
        DiTauDQANominalDiTauSelectionToolCfg, DiTauDQATauTruthMatchingToolCfg)
    kwargs.setdefault("NominalDiTauSelectionTool", acc.popToolsAndMerge(
        DiTauDQANominalDiTauSelectionToolCfg(flags)))
    kwargs.setdefault("DiTauTruthMatchingTool", acc.popToolsAndMerge(
        DiTauDQATauTruthMatchingToolCfg(flags)))

    return acc, kwargs


def PhysValDiTauCfg(flags, **kwargs):
    acc, kwargs = PhysValDiTau_common_cfg(flags, **kwargs)
   
    from AthenaCommon.Constants import WARNING
    kwargs.setdefault("EnableLumi", False)
    kwargs.setdefault("OutputLevel", WARNING)
    kwargs.setdefault("DetailLevel", 10)
    kwargs.setdefault("isMC", flags.Input.isMC)

    tool = CompFactory.PhysValDiTau(name=kwargs["DiTauContainerName"], **kwargs)
    acc.setPrivateTools(tool)
    return acc

def PhysValDiTauGMCfg(flags, name="PhysValDiTauGM", **kwargs):
    acc, kwargs = PhysValDiTau_common_cfg(flags, **kwargs)

    acc.addEventAlgo(CompFactory.PhysValDiTauGM(name, **kwargs))
    return acc
