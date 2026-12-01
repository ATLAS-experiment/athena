# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
# ====================================================================
# BPHY16.py
# ====================================================================

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import MetadataCategory


BPHYDerivationName = "BPHY16"
streamName = "StreamDAOD_BPHY16"


def BPHY16JpsiFinderCfg(flags, name, **kwargs):

    kwargs.setdefault("muAndMu", True)
    kwargs.setdefault("muAndTrack", False)
    kwargs.setdefault("TrackAndTrack", False)
    kwargs.setdefault("assumeDiMuons", True)    # If true, will assume dimu hypothesis and use PDG value for mu mass
    kwargs.setdefault("invMassUpper", 12000.0)
    kwargs.setdefault("invMassLower", 8000.)
    kwargs.setdefault("Chi2Cut", 20.)
    kwargs.setdefault("oppChargesOnly", True)
    kwargs.setdefault("atLeastOneComb", True)
    kwargs.setdefault("useCombinedMeasurement", False)  # Only takes effect if combOnly=True
    kwargs.setdefault("muonCollectionKey", "Muons")
    kwargs.setdefault("TrackParticleCollection", "InDetTrackParticles")
    kwargs.setdefault("useMCPCuts", False)
    kwargs.setdefault("BPHYDerivationName", "BPHY16")

    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import JpsiFinderCfg
    return JpsiFinderCfg(flags, name, **kwargs)


def BPHY16Cfg(flags):
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import (BPHY_V0ToolCfg, BPHY_InDetDetailedTrackSelectorToolCfg, BPHY_VertexPointEstimatorCfg, BPHY_TrkVKalVrtFitterCfg, Reco_VertexCfg, Select_onia2mumuCfg, ReVertexCfg)
    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import PrimaryVertexRefittingToolCfg
    acc = ComponentAccumulator()
    isSimulation = flags.Input.isMC

    # Configure common Public Tools
    V0Tools = acc.addPublicTool(acc.popToolsAndMerge(BPHY_V0ToolCfg(flags, BPHYDerivationName)))
    vkalvrt = acc.addPublicTool(acc.popToolsAndMerge(BPHY_TrkVKalVrtFitterCfg(flags, BPHYDerivationName)))   # VKalVrt vertex fitter
    trackselect = acc.addPublicTool(acc.popToolsAndMerge(BPHY_InDetDetailedTrackSelectorToolCfg(flags, BPHYDerivationName)))
    vpest = acc.addPublicTool(acc.popToolsAndMerge(BPHY_VertexPointEstimatorCfg(flags, BPHYDerivationName)))
    PVrefit = acc.addPublicTool(acc.popToolsAndMerge(PrimaryVertexRefittingToolCfg(flags)))

    augTools = []

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags,
                       name="BPHY16_Reco_mumu",
                       VertexSearchTool=acc.popToolsAndMerge(
                           BPHY16JpsiFinderCfg(flags,
                                               name="BPHY16JpsiFinder",
                                               TrkVertexFitterTool=vkalvrt,  # VKalVrt vertex fitter
                                               TrackSelectorTool=trackselect,
                                               VertexPointEstimator=vpest)),
                       OutputVtxContainerName="BPHY16OniaCandidates",
                       PVContainerName="PrimaryVertices",
                       RefPVContainerName="BPHY16RefittedPrimaryVertices1",
                       RefitPV=True,
                       V0Tools=V0Tools,
                       PVRefitter=PVrefit,
                       MaxPVrefit=100000,
                       DoVertexType=7)
    )))

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY16_Select_Upsi",
                            HypothesisName="Upsilon",
                            InputVtxContainerName="BPHY16OniaCandidates",
                            V0Tools=V0Tools,
                            VtxMassHypo=9460.30,
                            MassMin=8000.,
                            MassMax=12000.,
                            Chi2Max=200,
                            DoVertexType=7)
    )))

    BPHY16Plus2Tracks = CompFactory.Analysis.JpsiPlus2Tracks(name="BPHY16Plus2Tracks",
                                                             kaonkaonHypothesis=False,
                                                             pionpionHypothesis=False,
                                                             kaonpionHypothesis=False,
                                                             ManualMassHypo=[105.658, 105.658, 105.658, 105.658],
                                                             trkThresholdPt=0.0,
                                                             trkMaxEta=3.0,
                                                             BMassUpper=50000.0,
                                                             BMassLower=0,
                                                             oppChargesOnly=False,
                                                             Chi2Cut=100.0,
                                                             JpsiContainerKey="BPHY16OniaCandidates",
                                                             TrackParticleCollection="InDetTrackParticles",
                                                             MuonsUsedInJpsi="Muons",
                                                             ExcludeJpsiMuonsOnly=True,
                                                             RequireNMuonTracks=1,
                                                             TrkVertexFitterTool=vkalvrt,
                                                             TrackSelectorTool=trackselect,
                                                             UseMassConstraint=False)

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags, name="BPHY16FourTrackSelectAndWrite",
                       VertexSearchTool=BPHY16Plus2Tracks,
                       OutputVtxContainerName="BPHY16FourTrack",
                       PVContainerName="PrimaryVertices",
                       RefPVContainerName="BPHY16RefittedPrimaryVertices2",
                       RefitPV=True,
                       V0Tools=V0Tools,
                       PVRefitter=PVrefit,
                       MaxPVrefit=10000, DoVertexType=7)
    )))

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY16_Select_FourTracks",
                            HypothesisName="FourTracks",
                            InputVtxContainerName="BPHY16FourTrack",
                            V0Tools=V0Tools,
                            TrkMasses=[105.658, 105.658, 105.658, 105.658],
                            VtxMassHypo=18100.0,
                            MassMin=0,
                            MassMax=500000,
                            Chi2Max=BPHY16Plus2Tracks.Chi2Cut)
    )))

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        ReVertexCfg(flags,
                    name="BPHY16_ReVertex",
                    InputVtxContainerName="BPHY16FourTrack",
                    V0Tools=V0Tools,
                    TrackIndices=[2, 3],
                    PVRefitter=PVrefit,
                    TrkVertexFitterTool=vkalvrt,
                    OutputVtxContainerName="BPHY16TwoTrack")
    )))

    augTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="BPHY16_Select_TwoTracks",
                            HypothesisName="TwoTracks",
                            InputVtxContainerName="BPHY16TwoTrack",
                            V0Tools=V0Tools,
                            TrkMasses=[105.658, 105.658],
                            VtxMassHypo=18100.0,
                            MassMin=1,
                            MassMax=500000,
                            Chi2Max=90)
    )))

    from DerivationFrameworkTools.DerivationFrameworkToolsConfig import (
        xAODStringSkimmingToolCfg)
    BPHY16_SelectEvent = acc.getPrimaryAndMerge(xAODStringSkimmingToolCfg(
        flags, name="BPHY16_SelectEvent",
        expression="count(BPHY16FourTrack.passed_FourTracks) > 0"))

    skimTools = [BPHY16_SelectEvent]
    for t in skimTools:
        acc.addPublicTool(t)
    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel("BPHY16Kernel",
                                                                      AugmentationTools=augTools,
                                                                      # Only skim if not MC
                                                                      SkimmingTools=skimTools,
                                                                      ThinningTools=[]))

    # ====================================================================
    # Slimming
    # ====================================================================

    from DerivationFrameworkCore.SlimmingHelper import SlimmingHelper
    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg
    BPHY16SlimmingHelper = SlimmingHelper("BPHY16SlimmingHelper", NamesAndTypes=flags.Input.TypedCollections, flags=flags)
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import getDefaultAllVariables
    AllVariables = getDefaultAllVariables()
    StaticContent = []

    # Needed for trigger objects
    BPHY16SlimmingHelper.IncludeMuonTriggerContent = True
    BPHY16SlimmingHelper.IncludeBPhysTriggerContent = True

    # primary vertices
    AllVariables += ["PrimaryVertices"]
    StaticContent += ["xAOD::VertexContainer#BPHY16RefittedPrimaryVertices1"]
    StaticContent += ["xAOD::VertexAuxContainer#BPHY16RefittedPrimaryVertices1Aux."]
    StaticContent += ["xAOD::VertexContainer#BPHY16RefittedPrimaryVertices2"]
    StaticContent += ["xAOD::VertexAuxContainer#BPHY16RefittedPrimaryVertices2Aux."]

    # ID track particles
    AllVariables += ["InDetTrackParticles"]

    # combined / extrapolated muon track particles
    # (note: for tagged muons there is no extra TrackParticle collection since the ID tracks
    # are store in InDetTrackParticles collection)
    AllVariables += ["CombinedMuonTrackParticles"]
    AllVariables += ["ExtrapolatedMuonTrackParticles"]

    # muon container
    AllVariables += ["Muons"]

    StaticContent += ["xAOD::VertexContainer#%s" % acc.getPublicTool("BPHY16_Reco_mumu").OutputVtxContainerName]
    # we have to disable vxTrackAtVertex branch since it is not xAOD compatible
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % acc.getPublicTool("BPHY16_Reco_mumu").OutputVtxContainerName]

    StaticContent += ["xAOD::VertexContainer#%s" % acc.getPublicTool("BPHY16FourTrackSelectAndWrite").OutputVtxContainerName]
    # we have to disable vxTrackAtVertex branch since it is not xAOD compatible
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % acc.getPublicTool("BPHY16FourTrackSelectAndWrite").OutputVtxContainerName]

    StaticContent += ["xAOD::VertexContainer#%s" % acc.getPublicTool("BPHY16_Revertex").OutputVtxContainerName]
    # we have to disable vxTrackAtVertex branch since it is not xAOD compatible
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % acc.getPublicTool("BPHY16_Revertex").OutputVtxContainerName]

    # Truth information for MC only
    if isSimulation:
        AllVariables += ["TruthEvents", "TruthParticles", "TruthVertices", "MuonTruthParticles"]
    BPHY16SlimmingHelper.AllVariables = AllVariables
    BPHY16SlimmingHelper.StaticContent = StaticContent
    BPHY16ItemList = BPHY16SlimmingHelper.GetItemList()
    acc.merge(OutputStreamCfg(flags, "DAOD_BPHY16", ItemList=BPHY16ItemList, AcceptAlgs=["BPHY16Kernel"]))
    acc.merge(SetupMetaDataForStreamCfg(flags, "DAOD_BPHY16", AcceptAlgs=["BPHY16Kernel"], createMetadata=[MetadataCategory.CutFlowMetaData]))
    acc.printConfig(withDetails=True, summariseProps=True, onlyComponents=[], printDefaults=True)
    return acc
