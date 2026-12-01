# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
# ====================================================================
# BPHY21.py
# ====================================================================

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import MetadataCategory


BPHYDerivationName = "BPHY21"
streamName = "StreamDAOD_BPHY21"


def BPHY21JpsiFinderCfg(flags, name, **kwargs):

    kwargs.setdefault("muAndMu", True)
    kwargs.setdefault("muAndTrack", False)
    kwargs.setdefault("TrackAndTrack", False)
    kwargs.setdefault("assumeDiMuons", True)
    kwargs.setdefault("muonThresholdPt", 2700)
    kwargs.setdefault("invMassUpper", 3400.0)
    kwargs.setdefault("invMassLower", 2800.0)
    kwargs.setdefault("Chi2Cut", 10.)
    kwargs.setdefault("oppChargesOnly", True)
    kwargs.setdefault("combOnly", True)
    kwargs.setdefault("atLeastOneComb", False)
    kwargs.setdefault("useCombinedMeasurement", False)  # Only takes effect if combOnly=True
    kwargs.setdefault("muonCollectionKey", "Muons")
    kwargs.setdefault("TrackParticleCollection", "InDetTrackParticles")
    kwargs.setdefault("useMCPCuts", False)
    kwargs.setdefault("BPHYDerivationName", "BPHY21")

    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import JpsiFinderCfg
    return JpsiFinderCfg(flags, name, **kwargs)


def BPHY21Cfg(flags):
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

    # ====================================================================
    # TriggerCounting for Kernel1
    # ====================================================================

    BPHY21_triggerList = [
        "HLT_2mu10",
        "HLT_2mu10_nomucomb",
        "HLT_2mu14",
        "HLT_2mu14_nomucomb",
        "HLT_mu18_mu8noL1",
        "HLT_mu18_nomucomb_mu8noL1",
        "HLT_mu20_mu8noL1",
        "HLT_mu20_nomucomb_mu8noL1",
        "HLT_mu22_mu8noL1",
        "HLT_mu22_nomucomb_mu8noL1",
        "HLT_mu20_mu8noL1",
        "HLT_mu24_mu8noL1",
        "HLT_mu10_mu6_bJpsimumu",
        "HLT_mu22_mu8noL1_calotag_0eta010_L1MU1"
    ]

    augTools = []

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags,
                       name="BPHY21_JpsiSelectAndWrite",
                       VertexSearchTool=acc.popToolsAndMerge(
                           BPHY21JpsiFinderCfg(flags,
                                               name="BPHY21_JpsiFinder",
                                               TrkVertexFitterTool=vkalvrt,        # VKalVrt vertex fitter
                                               TrackSelectorTool=trackselect,
                                               VertexPointEstimator=vpest)),
                       OutputVtxContainerName="BPHY21_JpsiCandidates",
                       V0Tools=V0Tools,
                       PVRefitter=PVrefit,
                       PVContainerName="PrimaryVertices",
                       RefPVContainerName="SHOULDNOTBEUSED",
                       DoVertexType=1)
    )))

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY21_Select_Jpsi2mumu",
                            HypothesisName="Jpsi",
                            InputVtxContainerName="BPHY21_JpsiCandidates",
                            V0Tools=V0Tools,
                            VtxMassHypo=3096.900,
                            MassMin=2600.0,
                            MassMax=3600.0,
                            Chi2Max=200,
                            LxyMin=0.1,
                            DoVertexType=1)
    )))

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        AugOriginalCountsCfg(flags, name="BPHY21_AugOriginalCounts")
    )))

    if not isSimulation:  # Only Skim Data
        BPHY21_TriggerSkim = CompFactory.DerivationFramework.TriggerSkimmingTool(
            name="BPHY21_TriggerSkim",
            TriggerListOR=BPHY21_triggerList)
        acc.addPublicTool(BPHY21_TriggerSkim)

        from DerivationFrameworkTools.DerivationFrameworkToolsConfig import (
            xAODStringSkimmingToolCfg)
        BPHY21_SelectJpsiEvent = acc.getPrimaryAndMerge(xAODStringSkimmingToolCfg(
            flags, name="BPHY21_SelectJpsiEvent",
            expression="count(BPHY21_JpsiCandidates.passed_Jpsi) > 0"))

        BPHY21_SkimmingOR = CompFactory.DerivationFramework.FilterCombinationOR(
            "BPHY21_SkimmingOR",
            FilterList=[BPHY21_TriggerSkim, BPHY21_SelectJpsiEvent])
        acc.addPublicTool(BPHY21_SkimmingOR)

    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel("BPHY21Kernel",
                                                                      AugmentationTools=augTools,
                                                                      # Only skim if not MC
                                                                      SkimmingTools=[BPHY21_SkimmingOR] if not isSimulation else [],
                                                                      ThinningTools=[]))
    # ====================================================================
    # Slimming
    # ====================================================================
    from DerivationFrameworkCore.SlimmingHelper import SlimmingHelper
    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg
    BPHY21_SlimmingHelper = SlimmingHelper("BPHY21_SlimmingHelper", NamesAndTypes=flags.Input.TypedCollections, flags=flags)
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import getDefaultAllVariables
    BPHY21_AllVariables = getDefaultAllVariables()
    BPHY21_StaticContent = []

    # Needed for trigger objects
    BPHY21_SlimmingHelper.IncludeMuonTriggerContent = True
    BPHY21_SlimmingHelper.IncludeBPhysTriggerContent = True

    # primary vertices
    BPHY21_AllVariables += ["PrimaryVertices"]
    BPHY21_StaticContent += ["xAOD::VertexContainer#BPHY21_RefittedPrimaryVertices"]
    BPHY21_StaticContent += ["xAOD::VertexAuxContainer#BPHY21_RefittedPrimaryVerticesAux."]

    # ID track particles
    BPHY21_AllVariables += ["InDetTrackParticles"]

    # combined / extrapolated muon track particles
    # (note: for tagged muons there is no extra TrackParticle collection since the ID tracks
    # are store in InDetTrackParticles collection)
    BPHY21_AllVariables += ["CombinedMuonTrackParticles"]
    BPHY21_AllVariables += ["ExtrapolatedMuonTrackParticles"]

    # muon container
    BPHY21_AllVariables += ["Muons"]

    # Jpsi candidates
    BPHY21_StaticContent += ["xAOD::VertexContainer#%s" % acc.getPublicTool("BPHY21_JpsiSelectAndWrite").OutputVtxContainerName]
    # we have to disable vxTrackAtVertex branch since it is not xAOD compatible
    BPHY21_StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % acc.getPublicTool("BPHY21_JpsiSelectAndWrite").OutputVtxContainerName]

    # Tagging information (in addition to that already requested by usual algorithms)
    # AllVariables += ["GSFTrackParticles", "MuonSpectrometerTrackParticles" ]

    # Added by ASC
    # Truth information for MC only
    if isSimulation:
        BPHY21_AllVariables += ["TruthEvents", "TruthParticles", "TruthVertices", "MuonTruthParticles"]

    BPHY21_AllVariables = list(set(BPHY21_AllVariables))  # remove duplicates
    BPHY21_SlimmingHelper.AllVariables = BPHY21_AllVariables
    BPHY21_SlimmingHelper.StaticContent = BPHY21_StaticContent
    acc.merge(OutputStreamCfg(flags, "DAOD_BPHY21", ItemList=BPHY21_SlimmingHelper.GetItemList(), AcceptAlgs=["BPHY21Kernel"]))
    acc.merge(SetupMetaDataForStreamCfg(flags, "DAOD_BPHY21", AcceptAlgs=["BPHY21Kernel"], createMetadata=[MetadataCategory.CutFlowMetaData]))
    acc.printConfig(withDetails=True, summariseProps=True, onlyComponents=[], printDefaults=True)
    return acc
