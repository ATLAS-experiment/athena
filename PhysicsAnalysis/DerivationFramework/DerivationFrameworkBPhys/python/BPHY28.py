# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# ====================================================================
# BPHY28.py
# ====================================================================

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import MetadataCategory


BPHYDerivationName = "BPHY28"
streamName = "StreamDAOD_BPHY28"

MuMuContainerName = "BPHY28MuMuCandidates"
BsPhiMuMuContainerName = "BPHY28BsKKMuMuCandidates"


def BPHY28JpsiFinderCfg(flags, name, **kwargs):

    kwargs.setdefault("muAndMu", True)
    kwargs.setdefault("muAndTrack", False)
    kwargs.setdefault("TrackAndTrack", False)
    kwargs.setdefault("assumeDiMuons", True)
    kwargs.setdefault("invMassUpper", 100000.0)
    kwargs.setdefault("invMassLower", 0.0)
    kwargs.setdefault("Chi2Cut", 50.)  # this is chi2 cut
    kwargs.setdefault("oppChargesOnly", True)
    kwargs.setdefault("combOnly", True)
    kwargs.setdefault("atLeastOneComb", False)
    kwargs.setdefault("useCombinedMeasurement", False)  # Only takes effect if combOnly=True
    kwargs.setdefault("useMCPCuts", False)
    kwargs.setdefault("BPHYDerivationName", "BPHY28")

    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import JpsiFinderCfg
    return JpsiFinderCfg(flags, name, **kwargs)


def BPHY28Kernel(flags):

    from AthenaCommon.Logging import logging
    log = logging.getLogger(BPHYDerivationName)

    # Lists for better code organization
    augList = []  # List of active augmentation tools
    thinTrkVtxList = []  # List of reconstructed candidates to use for the thinning of tracks from vertices

    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import (
        BPHY_V0ToolCfg, BPHY_InDetDetailedTrackSelectorToolCfg,
        BPHY_VertexPointEstimatorCfg, BPHY_TrkVKalVrtFitterCfg,
        AugOriginalCountsCfg, Reco_VertexCfg, Select_onia2mumuCfg)
    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import PrimaryVertexRefittingToolCfg
    acc = ComponentAccumulator()
    isSimulation = flags.Input.isMC

    # Configure common Public Tools
    V0Tools = acc.addPublicTool(acc.popToolsAndMerge(BPHY_V0ToolCfg(flags, BPHYDerivationName)))
    vkalvrt = acc.addPublicTool(acc.popToolsAndMerge(BPHY_TrkVKalVrtFitterCfg(flags, BPHYDerivationName)))   # VKalVrt vertex fitter
    trackselect = acc.addPublicTool(acc.popToolsAndMerge(BPHY_InDetDetailedTrackSelectorToolCfg(flags, BPHYDerivationName)))
    vpest = acc.addPublicTool(acc.popToolsAndMerge(BPHY_VertexPointEstimatorCfg(flags, BPHYDerivationName)))
    PVrefit = acc.addPublicTool(acc.popToolsAndMerge(PrimaryVertexRefittingToolCfg(flags)))

    # LRT
    doLRT = flags.Tracking.doLargeD0
    if not doLRT:
        log.info("LRT tracks disabled")
    mainMuonInput = "StdWithLRTMuons" if doLRT else "Muons"
    mainIDInput = "InDetWithLRTTrackParticles" if doLRT else "InDetTrackParticles"
    if doLRT:
        from DerivationFrameworkLLP.LLPToolsConfig import LRTMuonMergerAlg
        from AthenaConfiguration.Enums import LHCPeriod
        acc.merge(LRTMuonMergerAlg(flags,
                                   PromptMuonLocation="Muons",
                                   LRTMuonLocation="MuonsLRT",
                                   OutputMuonLocation=mainMuonInput,
                                   CreateViewCollection=True,
                                   UseRun3WP=flags.GeoModel.Run == LHCPeriod.Run3))
        from DerivationFrameworkInDet.InDetToolsConfig import InDetLRTMergeCfg
        acc.merge(InDetLRTMergeCfg(flags))
    toRelink = ["InDetTrackParticles", "InDetLargeD0TrackParticles"] if doLRT else []
    MuonReLink = ["Muons", "MuonsLRT"] if doLRT else []

    augList.append(acc.addPublicTool(acc.popToolsAndMerge(
        AugOriginalCountsCfg(flags, name="BPHY28_AugOriginalCounts")
    )))

    augList.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags, name="BPHY28MuMuSelectAndWrite",
                       VertexSearchTool=acc.popToolsAndMerge(
                           BPHY28JpsiFinderCfg(flags,
                                               name="BPHY28MuMuFinder",
                                               muonCollectionKey=mainMuonInput,
                                               TrackParticleCollection=mainIDInput,
                                               TrkVertexFitterTool=vkalvrt,
                                               TrackSelectorTool=trackselect,
                                               VertexPointEstimator=vpest)),
                       OutputVtxContainerName=MuMuContainerName,
                       V0Tools=V0Tools,
                       PVRefitter=PVrefit,
                       RefPVContainerName="SHOULDNOTBEUSED",
                       RelinkTracks=toRelink,
                       RelinkMuons=MuonReLink,
                       DoVertexType=7)
    )))
    thinTrkVtxList += [MuMuContainerName]

    # a/ augment and select Jpsi->mumu candidates
    augList.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY28_Select_Jpsi2mumu",
                            HypothesisName="Jpsi",
                            InputVtxContainerName=MuMuContainerName,
                            V0Tools=V0Tools,
                            VtxMassHypo=3096.916,
                            MassMin=2000.0,
                            MassMax=3600.0,
                            Chi2Max=50, Do3d=False,  # this is chi2 cut
                            DoVertexType=7)
    )))

    BPHY28BsKKMuMu = CompFactory.Analysis.JpsiPlus2Tracks(name="BPHY28BsKKMuMu",
                                                          kaonkaonHypothesis=True,
                                                          pionpionHypothesis=False,
                                                          kaonpionHypothesis=False,
                                                          trkThresholdPt=500.0,
                                                          trkMaxEta=3.0,
                                                          BMassUpper=6500.0,
                                                          BMassLower=4500.0,
                                                          DiTrackMassUpper=1220,
                                                          DiTrackMassLower=820,
                                                          Chi2Cut=10.0,  # this is chi2/ndf cut
                                                          TrkQuadrupletMassUpper=6000.0,
                                                          TrkQuadrupletMassLower=4800.0,
                                                          JpsiContainerKey=MuMuContainerName,
                                                          TrackParticleCollection=mainIDInput,
                                                          MuonsUsedInJpsi=mainMuonInput,
                                                          TrkVertexFitterTool=vkalvrt,
                                                          TrackSelectorTool=trackselect,
                                                          UseMassConstraint=False)

    augList.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags, name="BPHY28BsKKSelectAndWrite",
                       VertexSearchTool=BPHY28BsKKMuMu,
                       OutputVtxContainerName=BsPhiMuMuContainerName,
                       V0Tools=V0Tools,
                       PVRefitter=PVrefit,
                       RefPVContainerName="BPHY28RefittedPrimaryVertices",
                       RefitPV=True, Do3d=False,
                       RelinkTracks=toRelink,
                       MaxPVrefit=10000, DoVertexType=7)
    )))
    thinTrkVtxList += [BsPhiMuMuContainerName]

    augList.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY28_Select_Bs2KKMuMu",
                            HypothesisName="Bs",
                            InputVtxContainerName=BsPhiMuMuContainerName,
                            V0Tools=V0Tools,
                            TrkMasses=[105.658, 105.658, 493.677, 493.677],
                            VtxMassHypo=5366.3,
                            MassMin=4500.0,
                            MassMax=6500.0, Do3d=False,
                            Chi2Max=50)  # this is chi2 cut
    )))

    # ====================================================================
    # Skimming
    # ====================================================================

    skimmingTools = []  # List of active skimming algorithms

    if not isSimulation:  # Only Skim Data
        from DerivationFrameworkTools.DerivationFrameworkToolsConfig import (
            xAODStringSkimmingToolCfg)
        skimmingTools.append(acc.getPrimaryAndMerge(
            xAODStringSkimmingToolCfg(
                flags, name="BPHY28_SelectBsKKMuMuEvent",
                expression="count(BPHY28BsKKMuMuCandidates.passed_Bs) > 0")
        ))

    # ====================================================================
    # Thinning
    # ====================================================================

    thinningTools = []  # List of active thinning algorithms

    # ID tracks
    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.Thin_vtxTrk(name="BPHY28_Thin_VtxTracks",
                                                    StreamName=streamName,
                                                    TrackParticleContainerName="InDetTrackParticles",
                                                    VertexContainerNames=thinTrkVtxList,
                                                    AcceptanceRadius=1.0,
                                                    IgnoreFlags=True)
    ))

    # LRT ID tracks
    if doLRT:
        thinningTools.append(acc.addPublicTool(
            CompFactory.DerivationFramework.Thin_vtxTrk(name="BPHY28_Thin_VtxTracks_LRT",
                                                        StreamName=streamName,
                                                        TrackParticleContainerName="InDetLargeD0TrackParticles",
                                                        VertexContainerNames=thinTrkVtxList,
                                                        AcceptanceRadius=1.0,
                                                        IgnoreFlags=True)
        ))

    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel("BPHY28Kernel",
                                                                      AugmentationTools=augList,
                                                                      # Only skim if not MC
                                                                      SkimmingTools=skimmingTools,
                                                                      ThinningTools=thinningTools))

    return acc


def BPHY28Cfg(flags):
    doLRT = flags.Tracking.doLargeD0
    isSimulation = flags.Input.isMC
    acc = BPHY28Kernel(flags)

    # ====================================================================
    # Slimming
    # ====================================================================

    from DerivationFrameworkCore.SlimmingHelper import SlimmingHelper
    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg
    BPHY28SlimmingHelper = SlimmingHelper("BPHY28SlimmingHelper", NamesAndTypes=flags.Input.TypedCollections, flags=flags)
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import getDefaultAllVariables
    AllVariables = getDefaultAllVariables()
    StaticContent = []

    # Needed for trigger objects
    BPHY28SlimmingHelper.IncludeMuonTriggerContent = True
    BPHY28SlimmingHelper.IncludeBPhysTriggerContent = True

    # primary vertices
    AllVariables += ["PrimaryVertices"]
    StaticContent += ["xAOD::VertexContainer#BPHY28RefittedPrimaryVertices"]
    StaticContent += ["xAOD::VertexAuxContainer#BPHY28RefittedPrimaryVerticesAux."]

    # ID track particles
    AllVariables += ["InDetTrackParticles", "InDetLargeD0TrackParticles"] if doLRT else ["InDetTrackParticles"]

    # combined / extrapolated muon track particles
    # (note: for tagged muons there is no extra TrackParticle collection since the ID tracks
    # are store in InDetTrackParticles collection)
    AllVariables += ["CombinedMuonTrackParticles"]
    AllVariables += ["ExtrapolatedMuonTrackParticles"]

    # muon container
    AllVariables += ["Muons", "MuonsLRT"] if doLRT else ["Muons"]

    # PhiMuMu candidates
    StaticContent += ["xAOD::VertexContainer#%s" % MuMuContainerName]
    # we have to disable vxTrackAtVertex branch since it is not xAOD compatible
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % MuMuContainerName]

    StaticContent += ["xAOD::VertexContainer#%s" % BsPhiMuMuContainerName]
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % BsPhiMuMuContainerName]

    # Tagging information (in addition to that already requested by usual algorithms)
    AllVariables += ["MuonSpectrometerTrackParticles"]
    SmartVar = ["Photons", "Electrons", "LRTElectrons"] if doLRT else ["Photons", "Electrons"]  # [ tagJetCollections ]

    # Truth information for MC only
    if isSimulation:
        AllVariables += ["TruthEvents", "TruthParticles", "TruthVertices", "MuonTruthParticles", "egammaTruthParticles"]

    AllVariables = list(set(AllVariables))  # remove duplicates

    BPHY28SlimmingHelper.AllVariables = AllVariables
    BPHY28SlimmingHelper.StaticContent = StaticContent
    BPHY28SlimmingHelper.SmartCollections = SmartVar
    BPHY28ItemList = BPHY28SlimmingHelper.GetItemList()
    acc.merge(OutputStreamCfg(flags, "DAOD_BPHY28", ItemList=BPHY28ItemList, AcceptAlgs=["BPHY28Kernel"]))
    acc.merge(SetupMetaDataForStreamCfg(flags, "DAOD_BPHY28", AcceptAlgs=["BPHY28Kernel"], createMetadata=[MetadataCategory.CutFlowMetaData]))
    acc.printConfig(withDetails=True, summariseProps=True, onlyComponents=[], printDefaults=True)
    return acc
