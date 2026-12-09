#
#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#


def TauDQAPrimitiveTauSelectionToolCfg(flags, **kwargs):
    kwargs.setdefault("ConfigPath", "")
    from ROOT import TauAnalysisTools
    selectioncuts = TauAnalysisTools.SelectionCuts 
    kwargs.setdefault("SelectionCuts", int(selectioncuts.CutAbsEta | selectioncuts.CutAbsCharge | selectioncuts.CutNTrack))
    kwargs.setdefault("PtMin", 0.0)
    kwargs.setdefault("JetIDWP", TauAnalysisTools.JETIDNONE)
    kwargs.setdefault("NTracks", (0, 1, 2, 3, 4, 5))
    kwargs.setdefault("AbsCharges", (0, 1, 2, 3))
    kwargs.setdefault("AbsEtaRegion", (0.0, 10.0))
    from TauAnalysisTools.TauAnalysisToolsConfig import TauSelectionToolCfg
    return TauSelectionToolCfg(flags, "PrimativeTauSelectionTool", **kwargs)

def TauDQANominalTauSelectionToolCfg(flags, **kwargs):
    kwargs.setdefault("ConfigPath", "")
    from ROOT import TauAnalysisTools
    selectioncuts = TauAnalysisTools.SelectionCuts 
    kwargs.setdefault("SelectionCuts", int(selectioncuts.CutPt | selectioncuts.CutAbsEta | selectioncuts.CutAbsCharge | selectioncuts.CutNTrack))
    kwargs.setdefault("PtMin", 20.0)
    kwargs.setdefault("JetIDWP", TauAnalysisTools.JETIDNONE)
    kwargs.setdefault("NTracks", (0, 1, 2, 3))
    kwargs.setdefault("AbsCharges", (0, 1, 2, 3))
    kwargs.setdefault("AbsEtaRegion", (0.0, 1.37, 1.52, flags.Tau.SeedMaxEta))
    from TauAnalysisTools.TauAnalysisToolsConfig import TauSelectionToolCfg
    return TauSelectionToolCfg(flags, "NominalTauSelectionTool", **kwargs)

def TauDQATauTruthMatchingToolCfg(flags, **kwargs):
    kwargs.setdefault("TruthElectronContainerName", "TruthElectrons")
    kwargs.setdefault("TruthMuonContainerName", "MuonTruthParticles")
    from TauAnalysisTools.TauAnalysisToolsConfig import TauTruthMatchingToolCfg
    return TauTruthMatchingToolCfg(flags, "TauTruthMatchingTool", **kwargs)


