# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# ====================================================================
# BPHY2.py
# ====================================================================

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import MetadataCategory

BPHYDerivationName = "BPHY2"
streamName = "StreamDAOD_BPHY2"


def BPHY2JpsiFinderCfg(flags, name, **kwargs):

    kwargs.setdefault("muAndMu", True)
    kwargs.setdefault("muAndTrack", False)
    kwargs.setdefault("TrackAndTrack", False)
    kwargs.setdefault("assumeDiMuons", True)
    kwargs.setdefault("invMassUpper", 4700.0)
    kwargs.setdefault("invMassLower", 2600.0)
    kwargs.setdefault("Chi2Cut", 15.)
    kwargs.setdefault("oppChargesOnly", True)
    kwargs.setdefault("combOnly", True)
    kwargs.setdefault("atLeastOneComb", False)
    kwargs.setdefault("useCombinedMeasurement", False)  # Only takes effect if combOnly=True
    kwargs.setdefault("useMCPCuts", False)
    kwargs.setdefault("BPHYDerivationName", "BPHY2")

    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import JpsiFinderCfg
    return JpsiFinderCfg(flags, name, **kwargs)


def BPHY2Cfg(flags):
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import (
        BPHY_V0ToolCfg, BPHY_InDetDetailedTrackSelectorToolCfg,
        BPHY_VertexPointEstimatorCfg, BPHY_TrkVKalVrtFitterCfg,
        AugOriginalCountsCfg, Reco_VertexCfg, Select_onia2mumuCfg)
    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import PrimaryVertexRefittingToolCfg
    acc = ComponentAccumulator()
    isSimulation = flags.Input.isMC

    # Configure common Public Tools
    V0Tools = acc.addPublicTool(acc.popToolsAndMerge(BPHY_V0ToolCfg(flags, BPHYDerivationName)))
    vkalvrt = acc.addPublicTool(acc.popToolsAndMerge(BPHY_TrkVKalVrtFitterCfg(flags, BPHYDerivationName)))     # VKalVrt vertex fitter
    trackselect = acc.addPublicTool(acc.popToolsAndMerge(BPHY_InDetDetailedTrackSelectorToolCfg(flags, BPHYDerivationName)))
    vpest = acc.addPublicTool(acc.popToolsAndMerge(BPHY_VertexPointEstimatorCfg(flags, BPHYDerivationName)))
    PVrefit = acc.addPublicTool(acc.popToolsAndMerge(PrimaryVertexRefittingToolCfg(flags)))

    augCollection = []

    augCollection.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags, name="BPHY2JpsiSelectAndWrite",
                       VertexSearchTool=acc.popToolsAndMerge(
                           BPHY2JpsiFinderCfg(flags,
                                              name="BPHY2JpsiFinder",
                                              TrkVertexFitterTool=vkalvrt,        # VKalVrt vertex fitter
                                              TrackSelectorTool=trackselect,
                                              VertexPointEstimator=vpest)),
                       OutputVtxContainerName="BPHY2JpsiCandidates",
                       RefPVContainerName="SHOULDNOTBEUSED",
                       V0Tools=V0Tools,
                       PVRefitter=PVrefit,
                       DoVertexType=1)
    )))

    BPHY2BsJpsiKK = CompFactory.Analysis.JpsiPlus2Tracks(name="BPHY2BsJpsiKK",
                                                         kaonkaonHypothesis=True,
                                                         pionpionHypothesis=False,
                                                         kaonpionHypothesis=False,
                                                         trkThresholdPt=800.0,
                                                         trkMaxEta=3.0,
                                                         BMassUpper=5800.0,
                                                         BMassLower=5000.0,
                                                         DiTrackMassUpper=1019.445 + 100.,
                                                         DiTrackMassLower=1019.445 - 100.,
                                                         Chi2Cut=8.0,
                                                         TrkQuadrupletMassUpper=6000.0,
                                                         TrkQuadrupletMassLower=4800.0,
                                                         JpsiContainerKey="BPHY2JpsiCandidates",
                                                         TrackParticleCollection="InDetTrackParticles",
                                                         MuonsUsedInJpsi="Muons",
                                                         TrkVertexFitterTool=vkalvrt,
                                                         TrackSelectorTool=trackselect,
                                                         UseMassConstraint=False)

    augCollection.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags, name="BPHY2BsKKSelectAndWrite",
                       VertexSearchTool=BPHY2BsJpsiKK,
                       OutputVtxContainerName="BPHY2BsJpsiKKCandidates",
                       RefPVContainerName="BPHY2RefittedPrimaryVertices",
                       RefitPV=True,
                       V0Tools=V0Tools,
                       PVRefitter=PVrefit,
                       MaxPVrefit=10000, DoVertexType=7)
    )))

    augCollection.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY2_Select_Psi2mumu",
                            HypothesisName="Psi",
                            InputVtxContainerName="BPHY2JpsiCandidates",
                            V0Tools=V0Tools,
                            VtxMassHypo=3686.09,
                            MassMin=3300.0,
                            MassMax=4500.0,
                            Chi2Max=200,
                            DoVertexType=7)
    )))

    augCollection.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY2_Select_Jpsi2mumu",
                            HypothesisName="Jpsi",
                            InputVtxContainerName="BPHY2JpsiCandidates",
                            V0Tools=V0Tools,
                            VtxMassHypo=3096.916,
                            MassMin=2000.0,
                            MassMax=3600.0,
                            Chi2Max=200,
                            DoVertexType=7)
    )))

    augCollection.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY2_Select_Bs2JpsiKK",
                            HypothesisName="Bs",
                            InputVtxContainerName="BPHY2BsJpsiKKCandidates",
                            V0Tools=V0Tools,
                            TrkMasses=[105.658, 105.658, 493.677, 493.677],
                            VtxMassHypo=5366.3,
                            MassMin=5000.0,
                            MassMax=5800.0,
                            Chi2Max=200)
    )))

    augCollection.append(acc.addPublicTool(acc.popToolsAndMerge(
        AugOriginalCountsCfg(flags, name="BPHY2_AugOriginalCounts")
    )))

    # ====================================================================
    # Skimming
    # ====================================================================

    skimmingTools = []

    if not isSimulation:  # Only Skim Data
        filterList = []

        from DerivationFrameworkTools.DerivationFrameworkToolsConfig import (
            xAODStringSkimmingToolCfg)
        filterList.append(acc.getPrimaryAndMerge(
            xAODStringSkimmingToolCfg(
                flags, name="BPHY2_SelectBsJpsiKKEvent",
                expression="count(BPHY2BsJpsiKKCandidates.passed_Bs > 0) > 0")
        ))
        # ====================================================================
        # Make event selection based on an OR of the input skimming tools
        # ====================================================================
        skimmingTools.append(acc.addPublicTool(
            CompFactory.DerivationFramework.FilterCombinationOR(
                "BPHY2SkimmingOR",
                FilterList=filterList)  # TODO Why are we using and OR here with only one item in the FilterList??
        ))

    # ====================================================================
    # Thinning
    # ====================================================================

    thinningTools = []

    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.Thin_vtxTrk(
            name="BPHY2_thinningTool_Tracks",
            TrackParticleContainerName="InDetTrackParticles",
            StreamName=streamName,
            VertexContainerNames=["BPHY2BsJpsiKKCandidates"],
            PassFlags=["passed_Bs"])
    ))

    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.Thin_vtxTrk(
            name="BPHY2_thinningTool_TracksPsi",
            TrackParticleContainerName="InDetTrackParticles",
            StreamName=streamName,
            VertexContainerNames=["BPHY2JpsiCandidates"],
            PassFlags=["passed_Psi", "passed_Jpsi"])
    ))

    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.BPhysPVThinningTool(
            name="BPHY2_thinningTool_PV",
            CandidateCollections=["BPHY2BsJpsiKKCandidates"],
            StreamName=streamName,
            KeepPVTracks=True)
    ))

    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.MuonTrackParticleThinning(name="BPHY2MuonTPThinningTool",
                                                                  MuonKey="Muons",
                                                                  StreamName=streamName,
                                                                  InDetTrackParticlesKey="InDetTrackParticles")
    ))

    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel("BPHY2Kernel",
                                                                      AugmentationTools=augCollection,
                                                                      # Only skim if not MC
                                                                      SkimmingTools=skimmingTools,
                                                                      ThinningTools=thinningTools))

    # ====================================================================
    # Slimming
    # ====================================================================

    from DerivationFrameworkCore.SlimmingHelper import SlimmingHelper
    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg
    BPHY2SlimmingHelper = SlimmingHelper("BPHY2SlimmingHelper", NamesAndTypes=flags.Input.TypedCollections, flags=flags)
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import getDefaultAllVariables
    AllVariables = getDefaultAllVariables()
    StaticContent = []

    # Needed for trigger objects
    BPHY2SlimmingHelper.IncludeMuonTriggerContent = True
    BPHY2SlimmingHelper.IncludeBPhysTriggerContent = True
    SmartVar = []
    # primary vertices
    SmartVar += ["PrimaryVertices"]
    StaticContent += ["xAOD::VertexContainer#BPHY2RefittedPrimaryVertices"]
    StaticContent += ["xAOD::VertexAuxContainer#BPHY2RefittedPrimaryVerticesAux."]

    # ID track particles
    AllVariables += ["InDetTrackParticles"]

    # combined / extrapolated muon track particles
    # (note: for tagged muons there is no extra TrackParticle collection since the ID tracks
    # are store in InDetTrackParticles collection)
    AllVariables += ["CombinedMuonTrackParticles"]

    # muon container
    SmartVar += ["Muons"]

    # Jpsi candidates
    StaticContent += ["xAOD::VertexContainer#%s" % acc.getPublicTool("BPHY2JpsiSelectAndWrite").OutputVtxContainerName]
    # we have to disable vxTrackAtVertex branch since it is not xAOD compatible
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % acc.getPublicTool("BPHY2JpsiSelectAndWrite").OutputVtxContainerName]

    StaticContent += ["xAOD::VertexContainer#%s" % acc.getPublicTool("BPHY2BsKKSelectAndWrite").OutputVtxContainerName]
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % acc.getPublicTool("BPHY2BsKKSelectAndWrite").OutputVtxContainerName]

    # Tagging information (in addition to that already requested by usual algorithms)
    AllVariables += ["MuonSpectrometerTrackParticles"]

    # Truth information for MC only
    if isSimulation:
        AllVariables += ["TruthEvents", "TruthParticles", "TruthVertices", "MuonTruthParticles"]

    BPHY2SlimmingHelper.AllVariables = AllVariables
    BPHY2SlimmingHelper.StaticContent = StaticContent
    BPHY2SlimmingHelper.SmartCollections = SmartVar
    BPHY2ItemList = BPHY2SlimmingHelper.GetItemList()
    acc.merge(OutputStreamCfg(flags, "DAOD_BPHY2", ItemList=BPHY2ItemList, AcceptAlgs=["BPHY2Kernel"]))
    acc.merge(SetupMetaDataForStreamCfg(flags, "DAOD_BPHY2", AcceptAlgs=["BPHY2Kernel"], createMetadata=[MetadataCategory.CutFlowMetaData]))
    acc.printConfig(withDetails=True, summariseProps=True, onlyComponents=[], printDefaults=True)
    return acc
