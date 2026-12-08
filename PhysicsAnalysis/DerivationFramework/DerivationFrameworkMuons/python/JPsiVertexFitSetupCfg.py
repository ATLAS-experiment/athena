# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory


def AddRecoMumuToolCfg(flags, name="MuonTPRecoMumu", **kwargs):
    result = ComponentAccumulator()

    if "V0Tools" not in kwargs:
        from TrkConfig.TrkVertexAnalysisUtilsConfig import V0ToolsCfg
        V0Tools = result.popToolsAndMerge(V0ToolsCfg(flags, "RecoMumuToolV0Tools"))
        result.addPublicTool(V0Tools)
        kwargs.setdefault("V0Tools", V0Tools)

    if "PVRefitter" not in kwargs:
        from JpsiUpsilonTools.JpsiUpsilonToolsConfig import (
            PrimaryVertexRefittingToolCfg)
        PVrefit = result.popToolsAndMerge(PrimaryVertexRefittingToolCfg(flags))
        result.addPublicTool(PVrefit)
        kwargs.setdefault("PVRefitter", PVrefit)

    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import Reco_mumuCfg
    result.setPrivateTools(result.popToolsAndMerge(
        Reco_mumuCfg(flags, name, **kwargs)
    ))
    return result


def AddJPsiVertexingFitterCfg(flags, prefix='', IdTrkContainer="InDetTrackParticles", MuonContainer="Muons"):
    result = ComponentAccumulator()

    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import JpsiFinderCfg

    MuonTP_Reco_mumu = result.addPublicTool(result.getPrimaryAndMerge(
        AddRecoMumuToolCfg(flags,
                           name=prefix + "MuonTP_Reco_mumu",
                           JpsiFinder=result.popToolsAndMerge(
                               JpsiFinderCfg(flags,
                                             muAndMu=False,
                                             muAndTrack=False,
                                             TrackAndTrack=True,
                                             assumeDiMuons=True,    # If true, will assume dimu hypothesis and use PDG value for mu mass
                                             invMassUpper=3500.0,
                                             invMassLower=2700.0,
                                             Chi2Cut=2000.,
                                             allChargeCombinations=True,
                                             oppChargesOnly=False,
                                             sameChargesOnly=False,
                                             trackThresholdPt=2500,
                                             muonThresholdPt=4000,
                                             atLeastOneComb=False,
                                             useCombinedMeasurement=False,  # Only takes effect if combOnly=True
                                             muonCollectionKey=MuonContainer,
                                             TrackParticleCollection=IdTrkContainer,
                                             useMCPCuts=True)
                           ),
                           OutputVtxContainerName=prefix + "JpsiCandidates",
                           PVContainerName="PrimaryVertices",
                           RefPVContainerName=prefix + "RefittedPrimaryVertices",
                           RefitPV=True,
                           MaxPVrefit=100000,
                           DoVertexType=7)
    ))
    the_alg = CompFactory.DerivationFramework.DerivationKernel(prefix + "JPsiVertexFitKernel",
                                                               AugmentationTools=[MuonTP_Reco_mumu])
    result.addEventAlgo(the_alg, primary=True)
    return result


def MuonTPOniaSelToolCfg(flags, name="MuonTP_Select_Jpsi2mumu", **kwargs):
    # a/ augment and select Jpsi->mumu candidates
    result = ComponentAccumulator()
    from TrkConfig.TrkVertexAnalysisUtilsConfig import V0ToolsCfg
    kwargs.setdefault("V0Tools", result.addPublicTool(result.popToolsAndMerge(
        V0ToolsCfg(flags, name + "JPsiSelV0Tools")
    )))
    kwargs.setdefault("HypothesisName", "Jpsi")
    kwargs.setdefault("VtxMassHypo", 3096.916)
    kwargs.setdefault("MassMin", 2700.0)
    kwargs.setdefault("MassMax", 3500.0)
    kwargs.setdefault("Chi2Max", 200)
    kwargs.setdefault("DoVertexType", 7)
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import Select_onia2mumuCfg
    result.setPrivateTools(result.popToolsAndMerge(
        Select_onia2mumuCfg(flags, name=name, **kwargs)
    ))
    return result


def AddJPsiVertexingSelectionCfg(flags, prefix=''):
    # a/ augment and select Jpsi->mumu candidates
    result = ComponentAccumulator()
    MuonTP_Select_Jpsi2mumu = result.addPublicTool(result.popToolsAndMerge(
        MuonTPOniaSelToolCfg(flags, prefix + "MuonTP_Select_Jpsi2mumu",
                             InputVtxContainerName=prefix + "JpsiCandidates")
    ))
    the_alg = CompFactory.DerivationFramework.DerivationKernel(prefix + "JPsiVertexFitSelector",
                                                               AugmentationTools=[MuonTP_Select_Jpsi2mumu])
    result.addEventAlgo(the_alg, primary=True)
    return result


def AddMCPJPsiVertexFitCfg(flags, prefix='', IdTrkContainer="InDetTrackParticles", MuonContainer="Muons"):
    result = ComponentAccumulator()
    result.merge(AddJPsiVertexingFitterCfg(flags, prefix=prefix, IdTrkContainer=IdTrkContainer, MuonContainer=MuonContainer))
    result.merge(AddJPsiVertexingSelectionCfg(flags, prefix=prefix))
    return result
