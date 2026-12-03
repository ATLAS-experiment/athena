# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#!/usr/bin/env python
# ====================================================================
# STDM16.py for c-fragmentation analysis
# Contact: eleni.skorda@cern.ch or andrew.chisolm@cern.ch
# ====================================================================

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import MetadataCategory
from AthenaCommon.Logging import logging
logSTDM16 = logging.getLogger('STDM16')

# Particle masses
massD0 = 1864.84  # MeV
massPiPlus = 139.570  # MeV
massKPlus = 493.677  # MeV

CandidatesContainerName = "STDM16_D0Candidates"
streamName = "StreamDAOD_STDM16"


def DStarSelectionToolCfg(flags, name, **kwargs):
    acc = ComponentAccumulator()
    kwargs.setdefault("InputVtxContainerName", CandidatesContainerName)
    kwargs.setdefault("DeltaMassMax", 200.0)
    acc.setPrivateTools(CompFactory.DerivationFramework.DStarSelectionTool(name=name, **kwargs))  # TODO Migrate to AthReentrantAlgorithm (ATLASG-3211)
    return acc


def STDM16JpsiFinderCfg(flags, name, **kwargs):

    kwargs.setdefault("muAndMu", False)
    kwargs.setdefault("muAndTrack", False)
    kwargs.setdefault("TrackAndTrack", True)
    kwargs.setdefault("assumeDiMuons", False)
    kwargs.setdefault("invMassUpper", 3000.0)
    kwargs.setdefault("invMassLower", 0.0)
    kwargs.setdefault("Chi2Cut", 200.)
    kwargs.setdefault("oppChargesOnly", True)
    kwargs.setdefault("atLeastOneComb", False)
    kwargs.setdefault("useCombinedMeasurement", False)  # Only takes effect if combOnly=True
    kwargs.setdefault("track1Mass", massPiPlus)  # Not very important, only used to calculate inv. mass cut, leave it loose here
    kwargs.setdefault("track2Mass", massPiPlus)  # Not very important, only used to calculate inv. mass cut, leave it loose here
    kwargs.setdefault("trackThresholdPt", 1000.0)
    kwargs.setdefault("muonCollectionKey", "Muons")
    kwargs.setdefault("TrackParticleCollection", "InDetTrackParticles")
    kwargs.setdefault("useMCPCuts", False)

    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import JpsiFinderCfg
    return JpsiFinderCfg(flags, name, **kwargs)


# Main algorithm config
def STDM16Kernel(flags, name='STDM16Kernel', **kwargs):
    """Configure the derivation framework driving algorithm (kernel) for STDM16"""
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import (BPHY_V0ToolCfg, BPHY_InDetDetailedTrackSelectorToolCfg, BPHY_VertexPointEstimatorCfg, BPHY_TrkVKalVrtFitterCfg, Reco_VertexCfg, Select_onia2mumuCfg)

    acc = ComponentAccumulator()

    # #============================================================================
    # # Adding jets, from DerivationFrameworkPhys/python/PhysCommonConfig.py
    # #============================================================================

    # MC truth
    if flags.Input.isMC:
        from DerivationFrameworkMCTruth.MCTruthCommonConfig import (
            AddStandardTruthContentsCfg,
            # AddHFAndDownstreamParticlesCfg,
            AddMiniTruthCollectionLinksCfg,
            AddPVCollectionCfg,
            AddTruthCollectionNavigationDecorationsCfg,
            TruthClassificationAugmentationsCfg,
            DFCommonTruthCharmAugmentationCfg,
        )
        acc.merge(TruthClassificationAugmentationsCfg(flags))
        acc.merge(DFCommonTruthCharmAugmentationCfg(flags))
        acc.merge(AddStandardTruthContentsCfg(flags))
        acc.merge(AddTruthCollectionNavigationDecorationsCfg(
            flags,
            TruthCollections=["TruthMuons",
                              "TruthBottom",
                              "TruthCharm"
                              ],
            prefix='STDM16_'))
        # Re-point links on reco objects
        acc.merge(AddMiniTruthCollectionLinksCfg(flags))
        acc.merge(AddPVCollectionCfg(flags))

    # InDet, Muon, Egamma common augmentations
    from DerivationFrameworkInDet.InDetCommonConfig import InDetCommonCfg
    from DerivationFrameworkMuons.MuonsCommonConfig import MuonsCommonCfg
    from DerivationFrameworkEGamma.EGammaCommonConfig import EGammaCommonCfg

    # TODO: need to find the new flags equivalent for the missing settings below, then we can
    # drop these kwargs and do everything via the flags
    acc.merge(InDetCommonCfg(flags,
                             DoVertexFinding=flags.Tracking.doVertexFinding,
                             AddPseudoTracks=flags.Tracking.doPseudoTracking,
                             DecoLRTTTVA=False,
                             DoR3LargeD0=flags.Tracking.doLargeD0,
                             StoreSeparateLargeD0Container=flags.Tracking.storeSeparateLargeD0Container,
                             MergeLRT=False))
    acc.merge(MuonsCommonCfg(flags))
    acc.merge(EGammaCommonCfg(flags))

    from DerivationFrameworkJetEtMiss.JetCommonConfig import JetCommonCfg
    # from DerivationFrameworkFlavourTag.FtagDerivationConfig import FtagJetCollectionsCfg

    acc.merge(JetCommonCfg(flags))

   # FTagJetColl = ['AntiKt4EMPFlowJets', 'AntiKt10UFOCSSKSoftDropBeta100Zcut10Jets']

    # acc.merge(FtagJetCollectionsCfg(flags,FTagJetColl))

    V0Tools = acc.addPublicTool(acc.popToolsAndMerge(BPHY_V0ToolCfg(flags, "STDM16")))
    vkalvrt = acc.addPublicTool(acc.popToolsAndMerge(BPHY_TrkVKalVrtFitterCfg(flags, "STDM16")))    # VKalVrt vertex fitter
    trackselect = acc.addPublicTool(acc.popToolsAndMerge(BPHY_InDetDetailedTrackSelectorToolCfg(flags, "STDM16")))
    vpest = acc.addPublicTool(acc.popToolsAndMerge(BPHY_VertexPointEstimatorCfg(flags, "STDM16")))

    # ====================================================================
    # AUGMENTATION TOOLS
    # Largely based on PhysicsAnalysis/DerivationFramework/DerivationFrameworkBPhys/share/BPHY1.py
    # ====================================================================

    augmentationTools = []

    # ====================================================================
    # Perform di-track vertex fit for D0 -> K- pi+ (and c.c.) candidates
    # ====================================================================

    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import PrimaryVertexRefittingToolCfg
    PVrefit = acc.addPublicTool(acc.popToolsAndMerge(PrimaryVertexRefittingToolCfg(flags)))

    D0_OutputVtxContainerName="STDM16_D0Candidates"
    augmentationTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags,
                       name="STDM16_Reco_D0",
                       VertexSearchTool=acc.popToolsAndMerge(
                           STDM16JpsiFinderCfg(flags,
                                               name="STDM16_Finder_D0",
                                               # OutputLevel                 = INFO,
                                               TrkVertexFitterTool=vkalvrt,        # VKalVrt vertex fitter
                                               TrackSelectorTool=trackselect,
                                               VertexPointEstimator=vpest)
                       ),
                       OutputVtxContainerName=D0_OutputVtxContainerName,
                       PVContainerName="PrimaryVertices",
                       V0Tools=V0Tools,
                       PVRefitter=PVrefit,
                       DoVertexType=7,  # ES not sure how this actually works, it only takes 7(all) and 1 but what does it mean ?????
                       RefPVContainerName="SHOULDNOTBEUSED",
                       RefitPV=False)
    )))

    # ====================================================================
    # Perform some selection on the D0 vertex candidates
    # ====================================================================

    # Loose D0 vertex cuts
    cutMinLxy = -999  # mm
    cutMinMass = 1600.0  # MeV
    cutMaxMass = 2100.0  # MeV
    cutMaxChiSq = 50.0

    # Need two of these, one for each track mass hypothesis
    augmentationTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="STDM16_Select_D0",
                            HypothesisName="D0",
                            InputVtxContainerName=D0_OutputVtxContainerName,
                            TrkMasses=[massPiPlus, massKPlus],
                            VtxMassHypo=massD0,
                            MassMin=cutMinMass,
                            MassMax=cutMaxMass,
                            Chi2Max=cutMaxChiSq,
                            LxyMin=cutMinLxy)
    )))

    augmentationTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Select_onia2mumuCfg(flags,
                            name="STDM16_Select_D0b",
                            HypothesisName="D0b",
                            InputVtxContainerName=D0_OutputVtxContainerName,
                            TrkMasses=[massKPlus, massPiPlus],
                            VtxMassHypo=massD0,
                            MassMin=cutMinMass,
                            MassMax=cutMaxMass,
                            Chi2Max=cutMaxChiSq,
                            LxyMin=cutMinLxy)
    )))

    # ====================================================================
    # Look for D*+ -> D0 + pi+ candidates by looking for tracks which
    # lead to low DeltaM w.r.t. D0 candidates. Good candidates (tracks and vertices)
    # are augmented with "passed_Dstar" flag
    # ====================================================================

    augmentationTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        DStarSelectionToolCfg(flags,
                              name="STDM16_DStarSelectionTool",
                              InputVtxContainerName=D0_OutputVtxContainerName,
                              DeltaMassMax=200.0)
    )))

    # =======================================
    # SKIMMING TOOLS
    # =======================================

    skimmingTools = []

    # ====================================================================
    # Only retain events with at least one D* candidate
    # ====================================================================

    # Skimming based on number of vertex candidates
    SelectExpression = "count(STDM16_D0Candidates.passed_Dstar) > 0"

    from DerivationFrameworkTools.DerivationFrameworkToolsConfig import (
        xAODStringSkimmingToolCfg)
    skimmingTools.append(acc.getPrimaryAndMerge(
        xAODStringSkimmingToolCfg(flags, name="STDM16_SelectEvent", expression=SelectExpression)
    ))

    # ====================================================================
    # THINNING TOOLS
    # ====================================================================
    thinningTools = []

    # ====================================================================
    # Only retain vertices passing loose D0 selection in Select_onia2mumu tool
    # ====================================================================

    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.Thin_vtxTrk(
            name="STDM16_Thin_Vertex",
            StreamName=streamName,
            ThinTracks=False,
            VertexContainerNames=["STDM16_D0Candidates"],
            PassFlags=["passed_Dstar"])
    ))

    # ====================================================================
    # Only retain tracks associated with above D0 vertices and soft pion
    # candiates found in DStarSelectionTool
    # ====================================================================

    from DerivationFrameworkTools.DerivationFrameworkToolsConfig import GenericObjectThinningCfg

    track_thinning_expression = "(InDetTrackParticles.trackPassDstar == 1)"
    thinningTools.append(acc.getPrimaryAndMerge(
        GenericObjectThinningCfg(flags,
                                 name="STDM16_Thin_Tracks",
                                 ContainerName="InDetTrackParticles",
                                 StreamName=streamName,
                                 SelectionString=track_thinning_expression)
    ))

    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel("STDM16Kernel",
                                                                      AugmentationTools=augmentationTools,
                                                                      SkimmingTools=skimmingTools,
                                                                      ThinningTools=thinningTools))

    return acc


def STDM16Cfg(flags):

    acc = STDM16Kernel(flags)
    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg
    from DerivationFrameworkCore.SlimmingHelper import SlimmingHelper
    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import getDefaultAllVariables

    # PFlow augmentation tool

    AllVariables = getDefaultAllVariables()
    StaticContent = []

    # primary vertices
    AllVariables += ["PrimaryVertices"]

    # ID track particles
    AllVariables += ["InDetTrackParticles"]

    # =======================================
    # Decide what to save
    # =======================================

    StaticContent += ["xAOD::VertexContainer#%s" % CandidatesContainerName]

    # we have to disable vxTrackAtVertex branch since it is not xAOD compatible
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % CandidatesContainerName]

    # # Truth information for MC only
    if flags.Input.isMC:
        AllVariables += ["TruthEvents", "TruthParticles", "TruthVertices", "MuonTruthParticles", "AntiKt4TruthJets", "AntiKt4TruthWZJets"]

    STDM16SlimmingHelper = SlimmingHelper("STDM16SlimmingHelper", NamesAndTypes=flags.Input.TypedCollections, flags=flags)

    STDM16SlimmingHelper.SmartCollections = ["AntiKt4EMPFlowJets",
                                             "EventInfo",
                                             "Muons",
                                             "PrimaryVertices",
                                             "InDetTrackParticles"]

    # This variable is augmented by DStarSelectionTool
    STDM16SlimmingHelper.ExtraVariables += ["InDetTrackParticles.trackPassDstar",
                                            "AntiKt4EMPFlowJets.ConeExclBHadronsFinal.ConeExclCHadronsFinal.GhostBHadronsFinal.GhostCHadronsFinal.GhostBHadronsFinalCount.GhostBHadronsFinalPt.GhostCHadronsFinalCount.GhostCHadronsFinalPt.GhostPartons.isJvtHS.isJvtPU.IsoFixedCone5PtPUsub",
                                            "TruthPrimaryVertices.t.x.y.z",
                                            "InDetTrackParticles.TTVA_AMVFVertices.TTVA_AMVFWeights.eProbabilityHT.numberOfTRTHits.numberOfTRTOutliers",
                                            "EventInfo.GenFiltHT.GenFiltMET.GenFiltHTinclNu.GenFiltPTZ.GenFiltFatJ.HF_Classification.HF_SimpleClassification",
                                            "TauJets.dRmax.etOverPtLeadTrk",
                                            "TauJets_MuonRM.dRmax.etOverPtLeadTrk",
                                            "HLT_xAOD__TrigMissingETContainer_TrigEFMissingET.ex.ey",
                                            "HLT_xAOD__TrigMissingETContainer_TrigEFMissingET_mht.ex.ey"]

    # Needed for trigger objects

    STDM16SlimmingHelper.IncludeJetTriggerContent = True
    STDM16SlimmingHelper.IncludeMuonTriggerContent = True
    STDM16SlimmingHelper.AllVariables = AllVariables
    STDM16SlimmingHelper.StaticContent = StaticContent
    STDM16ItemList = STDM16SlimmingHelper.GetItemList()

    acc.merge(OutputStreamCfg(flags, "DAOD_STDM16", ItemList=STDM16ItemList, AcceptAlgs=["STDM16Kernel"]))
    acc.merge(SetupMetaDataForStreamCfg(flags, "DAOD_STDM16", AcceptAlgs=["STDM16Kernel"], createMetadata=[MetadataCategory.CutFlowMetaData]))
    acc.printConfig(withDetails=True, summariseProps=True, onlyComponents=[], printDefaults=True)
    return acc
