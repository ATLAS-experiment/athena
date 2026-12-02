# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# ====================================================================
# BPHY1.py
# ====================================================================

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import MetadataCategory

BPHYDerivationName = "BPHY1"
streamName = "StreamDAOD_BPHY1"

OniaContainerName = "BPHY1OniaCandidates"


def BPHY1JpsiFinderCfg(flags, name, **kwargs):

    kwargs.setdefault("muAndMu", True)
    kwargs.setdefault("muAndTrack", False)
    kwargs.setdefault("TrackAndTrack", False)
    kwargs.setdefault("assumeDiMuons", True)    # If true, will assume dimu hypothesis and use PDG value for mu mass
    kwargs.setdefault("invMassUpper", 100000.0)
    kwargs.setdefault("invMassLower", 0.0)
    kwargs.setdefault("Chi2Cut", 200.)
    kwargs.setdefault("oppChargesOnly", True)
    kwargs.setdefault("atLeastOneComb", True)
    kwargs.setdefault("useCombinedMeasurement", False)  # Only takes effect if combOnly=True
    kwargs.setdefault("BPHYDerivationName", "BPHY1")

    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import JpsiFinderCfg
    return JpsiFinderCfg(flags, name, **kwargs)


def BPHY1Kernel(flags):
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import (
        BPHY_V0ToolCfg, BPHY_InDetDetailedTrackSelectorToolCfg,
        BPHY_VertexPointEstimatorCfg, BPHY_TrkVKalVrtFitterCfg,
        AugOriginalCountsCfg, Reco_VertexCfg, Select_onia2mumuCfg)
    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import PrimaryVertexRefittingToolCfg
    acc = ComponentAccumulator()

    doLRT = flags.Tracking.doLargeD0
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

    # Configure common Public Tools
    V0Tools = acc.addPublicTool(acc.popToolsAndMerge(BPHY_V0ToolCfg(flags, BPHYDerivationName)))
    vkalvrt = acc.addPublicTool(acc.popToolsAndMerge(BPHY_TrkVKalVrtFitterCfg(flags, BPHYDerivationName)))   # VKalVrt vertex fitter
    trackselect = acc.addPublicTool(acc.popToolsAndMerge(BPHY_InDetDetailedTrackSelectorToolCfg(flags, BPHYDerivationName)))
    vpest = acc.addPublicTool(acc.popToolsAndMerge(BPHY_VertexPointEstimatorCfg(flags, BPHYDerivationName)))
    PVrefit = acc.addPublicTool(acc.popToolsAndMerge(PrimaryVertexRefittingToolCfg(flags)))

    augTools = []

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        AugOriginalCountsCfg(flags, name="BPHY1_AugOriginalCounts")
    )))

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags,
                       name="BPHY1_Reco_mumu",
                       VertexSearchTool=acc.popToolsAndMerge(
                           BPHY1JpsiFinderCfg(flags,
                                              name="BPHY1JpsiFinder",
                                              muonCollectionKey=mainMuonInput,
                                              TrackParticleCollection=mainIDInput,
                                              TrkVertexFitterTool=vkalvrt,
                                              TrackSelectorTool=trackselect,
                                              VertexPointEstimator=vpest,
                                              useMCPCuts=False)),
                       OutputVtxContainerName=OniaContainerName,
                       RefPVContainerName="BPHY1RefittedPrimaryVertices",
                       RefitPV=True,
                       MaxPVrefit=100000,
                       V0Tools=V0Tools,
                       RelinkTracks=toRelink,
                       RelinkMuons=MuonReLink,
                       PVRefitter=PVrefit,
                       DoVertexType=7)
    )))

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY1_Select_Jpsi2mumu",
                            HypothesisName="Jpsi",
                            InputVtxContainerName="BPHY1OniaCandidates",
                            V0Tools=V0Tools,
                            VtxMassHypo=3096.916,
                            MassMin=2000.0,
                            MassMax=3600.0,
                            Chi2Max=200,
                            DoVertexType=7)
    )))

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY1_Select_Psi2mumu",
                            HypothesisName="Psi",
                            InputVtxContainerName="BPHY1OniaCandidates",
                            V0Tools=V0Tools,
                            VtxMassHypo=3686.09,
                            MassMin=3300.0,
                            MassMax=4500.0,
                            Chi2Max=200,
                            DoVertexType=7)
    )))

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY1_Select_Upsi2mumu",
                            HypothesisName="Upsi",
                            InputVtxContainerName="BPHY1OniaCandidates",
                            V0Tools=V0Tools,
                            VtxMassHypo=9460.30,
                            MassMin=7000.0,
                            MassMax=12500.0,
                            Chi2Max=200,
                            DoVertexType=7)
    )))

    # ====================================================================
    # Skimming
    # ====================================================================

    skimmingTools = []

    SelectExpression = "count(BPHY1OniaCandidates.passed_Jpsi) > 0 || count(BPHY1OniaCandidates.passed_Psi) > 0 || count(BPHY1OniaCandidates.passed_Upsi) > 0"
    from DerivationFrameworkTools.DerivationFrameworkToolsConfig import (
        xAODStringSkimmingToolCfg)
    skimmingTools.append(acc.getPrimaryAndMerge(
        xAODStringSkimmingToolCfg(
            flags, name="BPHY1_SelectEvent", expression=SelectExpression)  # TODO This should return a private tool
    ))

    # ====================================================================
    # Thinning
    # ====================================================================

    thinningTools = []

    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.Thin_vtxTrk(
            name="BPHY1Thin_vtxTrk",
            TrackParticleContainerName="InDetTrackParticles",
            StreamName=streamName,
            VertexContainerNames=["BPHY1OniaCandidates"],
            PassFlags=["passed_Jpsi", "passed_Psi", "passed_Upsi"])
    ))

    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.MuonTrackParticleThinning(name="BPHY1MuonTPThinningTool",
                                                                  MuonKey="Muons",
                                                                  StreamName=streamName,
                                                                  InDetTrackParticlesKey="InDetTrackParticles")
    ))
    if flags.Input.isMC:
        TruthSelection = "TruthParticles.pdgId == 443 || TruthParticles.pdgId == 100443 || TruthParticles.pdgId == 553 || TruthParticles.pdgId == 100553 || TruthParticles.pdgId == 200553"
        thinningTools.append(acc.addPublicTool(
            CompFactory.DerivationFramework.GenericTruthThinning(name="BPHY1TruthThinTool",
                                                                 StreamName=streamName,
                                                                 ParticleSelectionString=TruthSelection,
                                                                 PreserveDescendants=True,
                                                                 PreserveAncestors=True)
        ))

    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel("BPHY1Kernel",
                                                                      AugmentationTools=augTools,
                                                                      SkimmingTools=skimmingTools,
                                                                      ThinningTools=thinningTools))

    return acc


def BPHY1Cfg(flags):
    doLRT = flags.Tracking.doLargeD0
    acc = BPHY1Kernel(flags)

    # ====================================================================
    # Slimming
    # ====================================================================

    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg
    from DerivationFrameworkCore.SlimmingHelper import SlimmingHelper
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import getDefaultAllVariables
    AllVariables = getDefaultAllVariables()
    StaticContent = []

    # primary vertices
    AllVariables += ["PrimaryVertices"]
    StaticContent += ["xAOD::VertexContainer#BPHY1RefittedPrimaryVertices"]
    StaticContent += ["xAOD::VertexAuxContainer#BPHY1RefittedPrimaryVerticesAux."]

    # ID track particles
    AllVariables += ["InDetTrackParticles", "InDetLargeD0TrackParticles"] if doLRT else ["InDetTrackParticles"]

    # combined / extrapolated muon track particles
    # (note: for tagged muons there is no extra TrackParticle collection since the ID tracks
    # are store in InDetTrackParticles collection)
    AllVariables += ["CombinedMuonTrackParticles"]
    AllVariables += ["ExtrapolatedMuonTrackParticles"]

    # muon container
    AllVariables += ["Muons", "MuonsLRT"] if doLRT else ["Muons"]

    # Jpsi candidates
    StaticContent += ["xAOD::VertexContainer#%s" % OniaContainerName]
    # we have to disable vxTrackAtVertex branch since it is not xAOD compatible
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % OniaContainerName]

    # Truth information for MC only
    if flags.Input.isMC:
        AllVariables += ["TruthEvents", "TruthParticles", "TruthVertices", "MuonTruthParticles"]

    BPHY1SlimmingHelper = SlimmingHelper("BPHY1SlimmingHelper", NamesAndTypes=flags.Input.TypedCollections, flags=flags)
    # Needed for trigger objects
    BPHY1SlimmingHelper.IncludeMuonTriggerContent = True
    BPHY1SlimmingHelper.IncludeBPhysTriggerContent = True

    BPHY1SlimmingHelper.AllVariables = AllVariables
    BPHY1SlimmingHelper.StaticContent = StaticContent
    BPHY1ItemList = BPHY1SlimmingHelper.GetItemList()

    acc.merge(OutputStreamCfg(flags, "DAOD_BPHY1", ItemList=BPHY1ItemList, AcceptAlgs=["BPHY1Kernel"]))
    acc.merge(SetupMetaDataForStreamCfg(flags, "DAOD_BPHY1", AcceptAlgs=["BPHY1Kernel"], createMetadata=[MetadataCategory.CutFlowMetaData]))
    acc.printConfig(withDetails=True, summariseProps=True, onlyComponents=[], printDefaults=True)
    return acc
