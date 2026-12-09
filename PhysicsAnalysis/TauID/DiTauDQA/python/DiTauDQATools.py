#
#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#

def DiTauDQANominalDiTauSelectionToolCfg(flags, **kwargs):
    kwargs.setdefault("ConfigPath", "")
    from ROOT import TauAnalysisTools
    selectioncuts = TauAnalysisTools.DiTauSelectionCuts
    kwargs.setdefault("SelectionCuts", int(selectioncuts.DiTauCutPt | selectioncuts.DiTauCutAbsCharge))
    kwargs.setdefault("PtMin", 50.0)
    kwargs.setdefault("AbsCharge", 0)
    from TauAnalysisTools.DiTauAnalysisToolsConfig import DiTauSelectionToolCfg
    return DiTauSelectionToolCfg(flags, "NominalDiTauSelectionTool", **kwargs)

def DiTauDQATauTruthMatchingToolCfg(flags, **kwargs):
    from TauAnalysisTools.DiTauAnalysisToolsConfig import DiTauTruthMatchingToolCfg
    return DiTauTruthMatchingToolCfg(flags, "DiTauTruthMatchingTool", **kwargs)
