# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
# ====================================================================
# BPHY3.py
# ====================================================================

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import MetadataCategory

BPHYDerivationName = "BPHY3"
streamName = "StreamDAOD_BPHY3"


def BPHY3JpsiFinderCfg(flags, name, **kwargs):

    kwargs.setdefault("muAndMu", False)
    kwargs.setdefault("muAndTrack", False)
    kwargs.setdefault("TrackAndTrack", True)
    kwargs.setdefault("assumeDiMuons", False)    # If true, will assume dimu hypothesis and use PDG value for mu mass
    kwargs.setdefault("invMassUpper", 10000.0)
    kwargs.setdefault("invMassLower", 0.0)
    kwargs.setdefault("Chi2Cut", 100.)
    kwargs.setdefault("oppChargesOnly", True)
    kwargs.setdefault("atLeastOneComb", False)
    kwargs.setdefault("useCombinedMeasurement", False)  # Only takes effect if combOnly=True
    kwargs.setdefault("useMCPCuts", False)
    kwargs.setdefault("track1Mass", 139.57)  # Not very important, only used to calculate inv. mass cut, leave it loose here
    kwargs.setdefault("track2Mass", 139.57)
    kwargs.setdefault("BPHYDerivationName", "BPHY3")

    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import JpsiFinderCfg
    return JpsiFinderCfg(flags, name, **kwargs)


def BPHY3Cfg(flags):
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import (BPHY_V0ToolCfg, BPHY_InDetDetailedTrackSelectorToolCfg, BPHY_VertexPointEstimatorCfg, BPHY_TrkVKalVrtFitterCfg, Reco_VertexCfg, Select_onia2mumuCfg)
    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import PrimaryVertexRefittingToolCfg
    acc = ComponentAccumulator()

    # Configure common Public Tools
    V0Tools = acc.addPublicTool(acc.popToolsAndMerge(BPHY_V0ToolCfg(flags, BPHYDerivationName)))
    vkalvrt = acc.addPublicTool(acc.popToolsAndMerge(BPHY_TrkVKalVrtFitterCfg(flags, BPHYDerivationName)))   # VKalVrt vertex fitter
    trackselect = acc.addPublicTool(acc.popToolsAndMerge(BPHY_InDetDetailedTrackSelectorToolCfg(flags, BPHYDerivationName)))
    vpest = acc.addPublicTool(acc.popToolsAndMerge(BPHY_VertexPointEstimatorCfg(flags, BPHYDerivationName)))
    PVrefit = acc.addPublicTool(acc.popToolsAndMerge(PrimaryVertexRefittingToolCfg(flags)))

    augCollections = []

    augCollections.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags,
                       name="BPHY3_Reco_diTrk",
                       VertexSearchTool=acc.popToolsAndMerge(
                           BPHY3JpsiFinderCfg(flags,
                                              name="BPHY3JpsiFinder",
                                              TrkVertexFitterTool=vkalvrt,        # VKalVrt vertex fitter
                                              TrackSelectorTool=trackselect,
                                              VertexPointEstimator=vpest)),
                       OutputVtxContainerName="BPHY3VertexCandidates",
                       V0Tools=V0Tools,
                       PVRefitter=PVrefit,
                       RefPVContainerName="BPHY3RefittedPrimaryVertices")
    )))

    augCollections.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY3_Select_PiPi",
                            HypothesisName="PiPi",
                            InputVtxContainerName="BPHY3VertexCandidates",
                            V0Tools=V0Tools,
                            TrkMasses=[139.57, 139.57],
                            VtxMassHypo=497.614,
                            MassMin=300.0,
                            MassMax=700.0,
                            Chi2Max=20)
    )))

    augCollections.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY3_Select_KPi",
                            HypothesisName="KPi",
                            InputVtxContainerName="BPHY3VertexCandidates",
                            V0Tools=V0Tools,
                            TrkMasses=[493.677, 139.57],
                            VtxMassHypo=892.,
                            MassMin=0.0,
                            MassMax=3500.0,
                            Chi2Max=10)
    )))

    augCollections.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY3_Select_PiK",
                            HypothesisName="PiK",
                            InputVtxContainerName="BPHY3VertexCandidates",
                            V0Tools=V0Tools,
                            TrkMasses=[139.57, 493.677],
                            VtxMassHypo=892.,
                            MassMin=0.0,
                            MassMax=3500.0,
                            Chi2Max=10)
    )))

    augCollections.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY3_Select_KK",
                            HypothesisName="KK",
                            InputVtxContainerName="BPHY3VertexCandidates",
                            V0Tools=V0Tools,
                            TrkMasses=[493.677, 493.677],
                            VtxMassHypo=1019.461,
                            MassMin=0.0,
                            MassMax=1100.0,
                            Chi2Max=20)
    )))

    augCollections.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY3_Select_PP",
                            HypothesisName="PP",
                            InputVtxContainerName="BPHY3VertexCandidates",
                            V0Tools=V0Tools,
                            TrkMasses=[938.272, 938.272],
                            VtxMassHypo=3096.916,
                            MassMin=2800.0,
                            MassMax=3600.0,
                            Chi2Max=1)
    )))

    # ====================================================================
    # Skimming
    # ====================================================================

    skimmingTools = []

    expression = "count(BPHY3VertexCandidates.passed_PiPi) > 0 || count(BPHY3VertexCandidates.passed_KPi) > 0 || count(BPHY3VertexCandidates.passed_PiK) > 0 || count(BPHY3VertexCandidates.passed_KK) > 0 || count(BPHY3VertexCandidates.passed_PP) > 0"
    from DerivationFrameworkTools.DerivationFrameworkToolsConfig import (
        xAODStringSkimmingToolCfg)
    skimmingTools.append(acc.getPrimaryAndMerge(
        xAODStringSkimmingToolCfg(
            flags, name="BPHY3_SelectEvent", expression=expression)
    ))

    # ====================================================================
    # Thinning
    # ====================================================================

    thinningTools = []

    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.Thin_vtxTrk(
            name="BPHY3Thin_vtxTrk",
            TrackParticleContainerName="InDetTrackParticles",
            VertexContainerNames=["BPHY3VertexCandidates"],
            StreamName=streamName,
            PassFlags=["passed_PiPi", "passed_KPi", "passed_PiK", "passed_KK", "passed_PP"])
    ))

    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel(
        "BPHY3Kernel",
                     AugmentationTools=augCollections,
                     SkimmingTools=skimmingTools,
                     ThinningTools=thinningTools))

    # ====================================================================
    # Slimming
    # ====================================================================

    from DerivationFrameworkCore.SlimmingHelper import SlimmingHelper
    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg
    BPHY3SlimmingHelper = SlimmingHelper("BPHY3SlimmingHelper", NamesAndTypes=flags.Input.TypedCollections, flags=flags)
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import getDefaultAllVariables
    AllVariables = getDefaultAllVariables()
    StaticContent = []

    # primary vertices
    AllVariables += ["PrimaryVertices"]

    # ID track particles
    AllVariables += ["InDetTrackParticles"]

    # Vertex candidates
    StaticContent += ["xAOD::VertexContainer#%s" % acc.getPublicTool("BPHY3_Reco_diTrk").OutputVtxContainerName]
    # we have to disable vxTrackAtVertex branch since it is not xAOD compatible
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % acc.getPublicTool("BPHY3_Reco_diTrk").OutputVtxContainerName]
    BPHY3SlimmingHelper.AllVariables = AllVariables
    BPHY3SlimmingHelper.StaticContent = StaticContent
    BPHY3ItemList = BPHY3SlimmingHelper.GetItemList()
    acc.merge(OutputStreamCfg(flags, "DAOD_BPHY3", ItemList=BPHY3ItemList, AcceptAlgs=["BPHY3Kernel"]))
    acc.merge(SetupMetaDataForStreamCfg(flags, "DAOD_BPHY3", AcceptAlgs=["BPHY3Kernel"], createMetadata=[MetadataCategory.CutFlowMetaData]))
    acc.printConfig(withDetails=True, summariseProps=True, onlyComponents=[], printDefaults=True)
    return acc
