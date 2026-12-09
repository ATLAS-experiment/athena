# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
# ========================================================================
# HIGG9D1.py for J/psi+bbbar, J/psi+tautau and J/psi+diphoton
# This requires the flag "HIGG9D1" in Derivation_tf.py
# ========================================================================

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import MetadataCategory, LHCPeriod
from AthenaCommon.Logging import logging
log_HIGG9D1 = logging.getLogger('HIGG9D1')

streamName = "StreamDAOD_HIGG9D1"


def HIGG9D1KernelCfg(flags, name='HIGG9D1Kernel', **kwargs):
    """Configure the derivation framework driving algorithm (kernel) for HIGG9D1"""
    acc = ComponentAccumulator()

    doLRT = flags.Tracking.doLargeD0
    if doLRT:
        log_HIGG9D1.info("flags.Tracking.doLargeD0 is True")
    else:
        log_HIGG9D1.info("flags.Tracking.doLargeD0 is False")

    mainMuonInput = "StdWithLRTMuons" if doLRT else "Muons"
    mainIDInput = "InDetWithLRTTrackParticles" if doLRT else "InDetTrackParticles"
    if doLRT:
        from DerivationFrameworkLLP.LLPToolsConfig import LRTMuonMergerAlg
        acc.merge(LRTMuonMergerAlg(flags,
                                   PromptMuonLocation="Muons",
                                   LRTMuonLocation="MuonsLRT",
                                   OutputMuonLocation=mainMuonInput,
                                   CreateViewCollection=True,
                                   UseRun3WP=flags.GeoModel.Run is LHCPeriod.Run3))
        from DerivationFrameworkInDet.InDetToolsConfig import InDetLRTMergeCfg
        acc.merge(InDetLRTMergeCfg(flags, OutputTrackParticleLocation=mainIDInput))

    # New subsequence
    from AthenaCommon.CFElements import seqAND
    acc.addSequence(seqAND("HIGG9D1Sequence"))

    # Common augmentations
    from DerivationFrameworkPhys.PhysCommonConfig import PhysCommonAugmentationsCfg
    acc.merge(PhysCommonAugmentationsCfg(flags, TriggerListsHelper=kwargs['TriggerListsHelper']), sequenceName="HIGG9D1Sequence")

    # =================
    # onia Augmentations
    # =================
    oniaAugmentationTools = []
    MuonToRelink = ["Muons", "MuonsLRT"] if doLRT else []
    TrkToRelink = ["InDetTrackParticles", "InDetLargeD0TrackParticles"] if doLRT else []

    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import (
        BPHY_V0ToolCfg, BPHY_InDetDetailedTrackSelectorToolCfg,
        BPHY_VertexPointEstimatorCfg, BPHY_TrkVKalVrtFitterCfg,
        AugOriginalCountsCfg, Reco_VertexCfg, VertexTrackIsolationCfg)

    # Adds primary vertex counts and track counts to EventInfo before they are thinned
    oniaAugmentationTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        AugOriginalCountsCfg(flags, name="HIGG9D1_AugOriginalCounts")
    )))

    V0Tools = acc.addPublicTool(acc.popToolsAndMerge(BPHY_V0ToolCfg(flags, "HIGG9D1")))
    vkalvrt = acc.addPublicTool(acc.popToolsAndMerge(BPHY_TrkVKalVrtFitterCfg(flags, "HIGG9D1")))
    TrackSelector = acc.addPublicTool(acc.popToolsAndMerge(BPHY_InDetDetailedTrackSelectorToolCfg(flags, "HIGG9D1")))
    vpest = acc.addPublicTool(acc.popToolsAndMerge(BPHY_VertexPointEstimatorCfg(flags, "HIGG9D1")))
    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import PrimaryVertexRefittingToolCfg
    pvRefitter = acc.addPublicTool(acc.popToolsAndMerge(PrimaryVertexRefittingToolCfg(flags)))

    from JpsiUpsilonTools.JpsiUpsilonToolsConfig import JpsiFinderCfg

    oniaAugmentationTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags,
                       name="HIGG9D1_Jpsi",
                       VertexSearchTool=acc.popToolsAndMerge(
                           JpsiFinderCfg(flags,
                                         name="HIGG9D1JpsiFinder",
                                         muAndMu=True,
                                         muAndTrack=False,
                                         TrackAndTrack=False,
                                         assumeDiMuons=True,  # If true, will assume dimu hypothesis and use PDG value for mu mass
                                         trackThresholdPt=2400.,
                                         invMassLower=2600.0,
                                         invMassUpper=3500.0,
                                         Chi2Cut=20.,
                                         oppChargesOnly=True,
                                         atLeastOneComb=True,
                                         useCombinedMeasurement=False,  # Only takes effect if combOnly=True
                                         muonCollectionKey=mainMuonInput,
                                         TrackParticleCollection=mainIDInput,
                                         TrkVertexFitterTool=vkalvrt,  # VKalVrt vertex fitter
                                         TrackSelectorTool=TrackSelector,
                                         VertexPointEstimator=vpest,
                                         useMCPCuts=False)),
                       OutputVtxContainerName="HIGG9D1_JpsiCandidates",
                       PVContainerName="PrimaryVertices",
                       RefPVContainerName="HIGG9D1_JpsiRefittedPrimaryVertices",
                       RefitPV=True,
                       MaxPVrefit=100,
                       V0Tools=V0Tools,
                       RelinkTracks=TrkToRelink,
                       RelinkMuons=MuonToRelink,
                       PVRefitter=pvRefitter,
                       DoVertexType=7)
    )))

    oniaAugmentationTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        Reco_VertexCfg(flags,
                       name="HIGG9D1_Upsi",
                       VertexSearchTool=acc.popToolsAndMerge(
                           JpsiFinderCfg(flags,
                                         name="HIGG9D1UpsiFinder",
                                         muAndMu=True,
                                         muAndTrack=False,
                                         TrackAndTrack=False,
                                         assumeDiMuons=True,  # If true, will assume dimu hypothesis and use PDG value for mu mass
                                         trackThresholdPt=2400.,
                                         invMassLower=8900.0,
                                         invMassUpper=9900.0,
                                         Chi2Cut=20.,
                                         oppChargesOnly=True,
                                         atLeastOneComb=True,
                                         useCombinedMeasurement=False,  # Only takes effect if combOnly=True
                                         muonCollectionKey=mainMuonInput,
                                         TrackParticleCollection=mainIDInput,
                                         TrkVertexFitterTool=vkalvrt,  # VKalVrt vertex fitter
                                         TrackSelectorTool=TrackSelector,
                                         VertexPointEstimator=vpest,
                                         useMCPCuts=False)),
                       OutputVtxContainerName="HIGG9D1_UpsiCandidates",
                       PVContainerName="PrimaryVertices",
                       RefPVContainerName="HIGG9D1_UpsiRefittedPrimaryVertices",
                       RefitPV=True,
                       MaxPVrefit=100,
                       V0Tools=V0Tools,
                       RelinkTracks=TrkToRelink,
                       RelinkMuons=MuonToRelink,
                       PVRefitter=pvRefitter,
                       DoVertexType=7)
    )))

    from InDetTrackSelectionTool.InDetTrackSelectionToolConfig import (
        InDetTrackSelectionTool_Loose_Cfg)

    from IsolationAlgs.IsoToolsConfig import TrackIsolationToolCfg
    HIGG9D1_TrackIsoTool = acc.addPublicTool(acc.popToolsAndMerge(
        TrackIsolationToolCfg(flags,
                              name="HIGG9D1_TrackIsoTool",
                              TrackSelectionTool=acc.popToolsAndMerge(
                                  InDetTrackSelectionTool_Loose_Cfg(flags,
                                                                    name="HIGG9D1_isoTrackSelTool",
                                                                    maxZ0SinTheta=3.0,
                                                                    minPt=500.)))
                              ))

    oniaAugmentationTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        VertexTrackIsolationCfg(flags,
                                name="HIGG9D1_JpsiVtxTrkIsoDecor",
                                TrackIsoTool=HIGG9D1_TrackIsoTool,
                                TrackContainer="InDetTrackParticles",
                                InputVertexContainer="HIGG9D1_JpsiCandidates",
                                FixElecExclusion=False,
                                IncludeV0=False)
    )))

    oniaAugmentationTools.append(acc.addPublicTool(acc.popToolsAndMerge(
        VertexTrackIsolationCfg(flags,
                                name="HIGG9D1_UpsiVtxTrkIsoDecor",
                                TrackIsoTool=HIGG9D1_TrackIsoTool,
                                TrackContainer="InDetTrackParticles",
                                InputVertexContainer="HIGG9D1_UpsiCandidates",
                                FixElecExclusion=False,
                                IncludeV0=False)
    )))

    # =================
    # onia skimming
    # =================
    oniaSkimmingTools = [acc.addPublicTool(
        CompFactory.DerivationFramework.AnyVertexSkimmingTool(
            name="HIGG9D1_onia_skim",
            VertexContainerNames=["HIGG9D1_JpsiCandidates", "HIGG9D1_UpsiCandidates"])
        )]

    # Add skimming tool to subsequence
    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel(
        "HIGG9D1_onia_skimKernel",
        AugmentationTools=oniaAugmentationTools,
        SkimmingTools=oniaSkimmingTools),
                     sequenceName="HIGG9D1Sequence")

    # FTAG augmentations - run b-tagging on PFlow jets
    from BTagging.FlavorTaggingConfig import FlavorTaggingCfg
    acc.merge(FlavorTaggingCfg(flags, "AntiKt4EMPFlowJets"), sequenceName="HIGG9D1Sequence")

    # Common calo decoration tools
    from DerivationFrameworkCalo.DerivationFrameworkCaloConfig import (CaloDecoratorKernelCfg, ClusterEnergyPerLayerDecoratorCfg)
    acc.merge(CaloDecoratorKernelCfg(flags), sequenceName="HIGG9D1Sequence")

    # ===========================
    # bb / tautau / yy skimming
    # ===========================

    # ==============================================
    # Augmentations for HIGG9D1_bb_tautau_yy_skimKernel
    # ==============================================
    # Adding missing cluster energy decorators
    augmentationTools = []
    cluster_sizes = (3, 5), (5, 7), (7, 7)
    for neta, nphi in cluster_sizes:
        cename = "ClusterEnergyPerLayerDecorator_%sx%s" % (neta, nphi)
        ClusterEnergyPerLayerDecorator = acc.popToolsAndMerge(ClusterEnergyPerLayerDecoratorCfg(flags, neta=neta, nphi=nphi, name=cename))
        acc.addPublicTool(ClusterEnergyPerLayerDecorator)
        augmentationTools.append(ClusterEnergyPerLayerDecorator)

    # ==============================================
    # Skimming Tools for HIGG9D1_bb_tautau_yy_skimKernel
    # ==============================================
    filterList = []
    from DerivationFrameworkTools.DerivationFrameworkToolsConfig import (
        xAODStringSkimmingToolCfg)

    # b-jets
    # https://indico.cern.ch/event/273466/contributions/616597/attachments/492353/680556/summary.pdf
    HIGG9D1_smallR_EMPFlow_2j_sel = "count(AntiKt4EMPFlowJets.pt > 18*GeV && abs(AntiKt4EMPFlowJets.eta) < 2.8) >= 2"
    HIGG9D1_smallR_EMPFlow_1j_sel = "count(AntiKt4EMPFlowJets.pt > 33*GeV && abs(AntiKt4EMPFlowJets.eta) < 2.8) >= 1"
    # https://gitlab.cern.ch/atlas/athena/-/blob/main/PhysicsAnalysis/JetTagging/JetTagPerformanceCalibration/xAODBTaggingEfficiency/Root/BTaggingSelectionTool.cxx
    # fraction_c (0.2), fraction_tau (0.01) and cutvalue (0.844) from TDirectory "GN2v01/AntiKt4EMPFlowJets/FixedCutBEff_77" of
    # /cvmfs/atlas.cern.ch/repo/sw/database/GroupData/xAODBTaggingEfficiency/13TeV/MC20_2024-10-17_GN2v01_v1.root (run-2) and
    # /cvmfs/atlas.cern.ch/repo/sw/database/GroupData/xAODBTaggingEfficiency/13p6TeV/MC23_2024-10-17_GN2v01_v1.root (run-3)
    HIGG9D1_smallR_EMPFlow_1b_sel = "count(AntiKt4EMPFlowJets.pt > 18*GeV && abs(AntiKt4EMPFlowJets.eta) < 2.8 && log(AntiKt4EMPFlowJets.GN2v01_pb/(0.2*AntiKt4EMPFlowJets.GN2v01_pc + (1.-0.2-0.01)*AntiKt4EMPFlowJets.GN2v01_pu + 0.01*AntiKt4EMPFlowJets.GN2v01_ptau))>=0.844) >= 1"
    # Drop FTAG requirement for Run 4 as WPs are not available
    # Should ultimately be reworked into a precomputed flag with an FTAG tool rather than hardcoding the FTAG discriminant cut
    if flags.GeoModel.Run >= LHCPeriod.Run4:
        HIGG9D1_smallR_EMPFlow_1b_sel = "count(AntiKt4EMPFlowJets.pt > 18*GeV && abs(AntiKt4EMPFlowJets.eta) < 2.8) >= 1"

    HIGG9D1_bjet_sel = "%s && %s && %s" % (HIGG9D1_smallR_EMPFlow_2j_sel, HIGG9D1_smallR_EMPFlow_1j_sel, HIGG9D1_smallR_EMPFlow_1b_sel)
    filterList.append(acc.getPrimaryAndMerge(
        xAODStringSkimmingToolCfg(flags,
                                  name="HIGG9D1_bb_skim",
                                  expression=HIGG9D1_bjet_sel)
    ))

    # taus
    HIGG9D1_tauTrks = '(TauJets.nTracks + TauJets.nTracksIsolation >= 1 && TauJets.nTracks + TauJets.nTracksIsolation <= 8)'
    HIGG9D1_tauLead = '(TauJets.pt > 23.0*GeV || TauJets.ptFinalCalib > 23.0*GeV)'
    HIGG9D1_tauSubl = '(TauJets.pt > 18.0*GeV || TauJets.ptFinalCalib > 18.0*GeV)'
    HIGG9D1_tauId = 'TauJets.DFTauGNTauLoose'
    HIGG9D1_tauReq0 = 'count( ' + HIGG9D1_tauSubl + ' && ' + HIGG9D1_tauTrks + ' ) >= 2'
    HIGG9D1_tauReq1 = 'count( ' + HIGG9D1_tauSubl + ' && ' + HIGG9D1_tauTrks + ' && ' + HIGG9D1_tauId + ' ) >= 1'
    HIGG9D1_tauReq2 = 'count( ' + HIGG9D1_tauLead + ' && ' + HIGG9D1_tauTrks + ' ) >= 1'
    HIGG9D1_tau_sel = "%s && %s && %s" % (HIGG9D1_tauReq0, HIGG9D1_tauReq1, HIGG9D1_tauReq2)

    filterList.append(acc.getPrimaryAndMerge(
        xAODStringSkimmingToolCfg(flags,
                                  name="HIGG9D1_tautau_skim",
                                  expression=HIGG9D1_tau_sel)
    ))

    # diphoton
    from DerivationFrameworkHiggs.SkimmingToolHIGG1Config import SkimmingToolHIGG1Cfg
    filterList.append(acc.addPublicTool(acc.popToolsAndMerge(
        SkimmingToolHIGG1Cfg(flags,
                             name="HIGG9D1_yy_skim",
                             RequireGRL=False,
                             ReqireLArError=True,
                             RequireTrigger=False,
                             RequirePreselection=True,
                             RequireKinematic=False,
                             RequireQuality=False,  # True: "Tight" ID; False: DFCommonPhotonsIsEMLoose
                             RequireIsolation=False,  # dummy
                             RequireInvariantMass=False,
                             IncludeSingleMergedElectronPreselection=False,
                             IncludeSingleElectronPreselection=False,
                             IncludeDoubleElectronPreselection=False,
                             IncludeSingleMuonPreselection=False,
                             IncludeDoubleMuonPreselection=False,
                             IncludePhotonDoubleElectronPreselection=False,
                             IncludePhotonMergedElectronPreselection=False,
                             IncludeHighPtPhotonElectronPreselection=False,
                             IncludeDoublePhotonPreselection=True,  # di-photon requirement
                             MinimumPhotonPt=4800.0,
                             RemoveCrack=True,
                             MaxEta=2.47)
    )))

    skimmingTools = []
    # Combine skims with OR
    skimmingTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.FilterCombinationOR(
            name="HIGG9D1_bb_tautau_yy_skim",
            FilterList=filterList
        )))

    # Add skimming tool to subsequence
    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel(
        "HIGG9D1_bb_tautau_yy_skimKernel",
        AugmentationTools=augmentationTools,
        SkimmingTools=skimmingTools),
                     sequenceName="HIGG9D1Sequence")

    from IsolationAlgs.DerivationTrackIsoConfig import DerivationTrackIsoCfg
    acc.merge(DerivationTrackIsoCfg(flags, object_types=("Electrons", "Photons", "Muons"), sequenceName="HIGG9D1Sequence"))

    # IFF augmentation - Adding Lepton Taggers
    from LeptonTaggers.LeptonTaggersConfig import DecoratePLITAlgsCfg
    acc.merge(DecoratePLITAlgsCfg(flags), sequenceName="HIGG9D1Sequence")

    from IsolationSelection.IsolationSelectionConfig import IsoCloseByAlgsCfg
    contNames = ["Muons", "Electrons", "Photons"]
    acc.merge(IsoCloseByAlgsCfg(flags, isPhysLite=False, containerNames=contNames, useSelTools=True, stream_name=kwargs['StreamName']), sequenceName="HIGG9D1Sequence")

    # ===================================================
    # diphoton vertex augmentation
    # ===================================================
    from DerivationFrameworkEGamma.EGammaToolsConfig import PhotonVertexSelectionWrapperKernelCfg
    acc.merge(PhotonVertexSelectionWrapperKernelCfg(flags), sequenceName="HIGG9D1Sequence")

    from DerivationFrameworkHiggs.HIGG1D1CustomVertexConfig import DiphotonVertexDecoratorCfg
    DiphotonVertexDecorator = acc.addPublicTool(acc.popToolsAndMerge(
        DiphotonVertexDecoratorCfg(flags,
                                   MinimumPhotonPt=4800.0,
                                   DiphotonVertexContainer="HIGG9D1_DiphotonPrimaryVertices")
    ))
    acc.addEventAlgo(CompFactory.DerivationFramework.CommonAugmentation(name="DiphotonVertexAugmentation", AugmentationTools=[DiphotonVertexDecorator]), sequenceName="HIGG9D1Sequence")

    if flags.Input.isMC:
        # ===================================================
        # HEAVY FLAVOR CLASSIFICATION FOR ttbar+jets EVENTS
        # ===================================================
        from DerivationFrameworkMCTruth.HFClassificationCommonConfig import HFClassificationCommonCfg
        acc.merge(HFClassificationCommonCfg(flags), sequenceName="HIGG9D1Sequence")

    # =======================
    # Thinning tools for HIGG9D1Kernel
    # =======================
    thinningTools = []

    # Include inner detector tracks associated with muons
    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.MuonTrackParticleThinning(
            name="HIGG9D1MuonTPThinningTool",
            StreamName=kwargs['StreamName'],
            MuonKey="Muons",
            InDetTrackParticlesKey="InDetTrackParticles")
    ))

    # Include inner detector tracks associated with electonrs
    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.EgammaTrackParticleThinning(
            name="HIGG9D1ElectronTPThinningTool",
            SGKey="Electrons",
            StreamName=kwargs['StreamName'],
            GSFTrackParticlesKey="GSFTrackParticles",
            InDetTrackParticlesKey="InDetTrackParticles")
    ))

    # Include inner detector tracks associated with photons
    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.EgammaTrackParticleThinning(
            name="HIGG9D1PhotonTPThinningTool",
            SGKey="Photons",
            StreamName=kwargs['StreamName'],
            GSFTrackParticlesKey="GSFTrackParticles",
            GSFConversionVerticesKey="GSFConversionVertices",
            InDetTrackParticlesKey="InDetTrackParticles")
    ))

    # Include inner detector tracks associated with taus
    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.TauTrackParticleThinning(
            name="HIGG9D1TauTPThinningTool",
            StreamName=kwargs['StreamName'],
            TauKey="TauJets",
            InDetTrackParticlesKey="InDetTrackParticles",
            DoTauTracksThinning=True,
            TauTracksKey="TauTracks")
    ))

    # ID tracks associated to vertices
    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.Thin_vtxTrk(
            name="HIGG9D1_ThinVtxTracks",
            StreamName=kwargs['StreamName'],
            TrackParticleContainerName="InDetTrackParticles",
            VertexContainerNames=[acc.getPublicTool("HIGG9D1_Jpsi").OutputVtxContainerName, acc.getPublicTool("HIGG9D1_Upsi").OutputVtxContainerName],
            IgnoreFlags=True)
    ))

    # Truth thinning
    if flags.Input.isMC:
        from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import MenuTruthThinningCfg
        thinningTools.append(acc.getPrimaryAndMerge(
            MenuTruthThinningCfg(flags,
                                 name="HIGG9D1TruthTool",
                                 StreamName=kwargs['StreamName'],
                                 ParticlesKey="TruthParticles",
                                 VerticesKey="TruthVertices",
                                 WritePartons=False,
                                 WriteHadrons=True,
                                 WriteBHadrons=True,
                                 WriteCHadrons=True,
                                 WriteGeant=False,
                                 WriteTauHad=True,
                                 WriteBSM=True,
                                 WriteBosons=True,
                                 WriteBSMProducts=True,
                                 WriteBosonProducts=False,
                                 WriteTopAndDecays=True,
                                 WriteEverything=False,
                                 WriteAllLeptons=True,
                                 WriteNotPhysical=False,
                                 PreserveDescendants=False,
                                 PreserveGeneratorDescendants=True,
                                 PreserveAncestors=True)
        ))

    # Apply thinning
    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel(name, ThinningTools=thinningTools), sequenceName="HIGG9D1Sequence")

    return acc


def HIGG9D1Cfg(flags):
    log_HIGG9D1.info('****************** STARTING HIGG9D1 ******************')

    acc = ComponentAccumulator()

    # Get the lists of triggers needed for trigger matching.
    # This is needed at this scope (for the slimming) and further down in the config chain
    # for actually configuring the matching, so we create it here and pass it down
    # TODO: this should ideally be called higher up to avoid it being run multiple times in a train
    from DerivationFrameworkPhys.TriggerListsHelper import TriggerListsHelper
    HIGG9D1TriggerListsHelper = TriggerListsHelper(flags)

    # dedicated augmentations
    acc.merge(HIGG9D1KernelCfg(flags, name="HIGG9D1Kernel", StreamName=streamName, TriggerListsHelper=HIGG9D1TriggerListsHelper))

    # =============================
    # Define contents of the format
    # =============================
    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg
    from DerivationFrameworkCore.SlimmingHelper import SlimmingHelper

    HIGG9D1SlimmingHelper = SlimmingHelper("HIGG9D1SlimmingHelper", NamesAndTypes=flags.Input.TypedCollections, flags=flags)
    HIGG9D1SlimmingHelper.SmartCollections = [
        "EventInfo",
        "Electrons",
        "Photons",
        "Muons",
        "PrimaryVertices",
        "InDetTrackParticles",
        "AntiKt4EMTopoJets",
        "AntiKt4EMPFlowJets",

        "MET_Baseline_AntiKt4EMTopo",
        "MET_Baseline_AntiKt4EMPFlow",
        "TauJets",
        "TauJets_MuonRM",
        "DiTauJets",
        "DiTauJetsLowPt",
        "AntiKt10UFOCSSKSoftDropBeta100Zcut10Jets"]

    if flags.Tau.TauEleRM_isAvailable:
        HIGG9D1SlimmingHelper.SmartCollections.append("TauJets_EleRM")

    from DerivationFrameworkBPhys.CommonBPhysMethodsConfig import getDefaultAllVariables
    AllVariables = getDefaultAllVariables()
    AllVariables += ["PrimaryVertices"]
    AllVariables += ["CombinedMuonTrackParticles"]

    doLRT = flags.Tracking.doLargeD0
    AllVariables += ["InDetTrackParticles", "InDetLargeD0TrackParticles"] if doLRT else ["InDetTrackParticles"]
    AllVariables += ["Muons", "MuonsLRT"] if doLRT else ["Muons"]
    AllVariables += ["MuonSegments"]

    # Additional content (shallow copy of PrimaryVertices)
    HIGG9D1SlimmingHelper.AppendToDictionary.update({
        "HIGG9D1_DiphotonPrimaryVertices": "xAOD::VertexContainer",
        "HIGG9D1_DiphotonPrimaryVerticesAux": "xAOD::ShallowAuxContainer"
    })
    AllVariables += ["HIGG9D1_DiphotonPrimaryVertices"]

    HIGG9D1_Jpsi = acc.getPublicTool("HIGG9D1_Jpsi")  # TODO Update this line once Reco_Vertex becomes an AthReentrantAlgorithm (ATLASG-3211)
    HIGG9D1_Upsi = acc.getPublicTool("HIGG9D1_Upsi")  # TODO Update this line once Reco_Vertex becomes an AthReentrantAlgorithm (ATLASG-3211)

    StaticContent = []
    if HIGG9D1_Jpsi.RefitPV:
        StaticContent += ["xAOD::VertexContainer#%s" % HIGG9D1_Jpsi.RefPVContainerName]
        StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % HIGG9D1_Jpsi.RefPVContainerName]
    if HIGG9D1_Upsi.RefitPV:
        StaticContent += ["xAOD::VertexContainer#%s" % HIGG9D1_Upsi.RefPVContainerName]
        StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % HIGG9D1_Upsi.RefPVContainerName]
    StaticContent += ["xAOD::VertexContainer#%s" % HIGG9D1_Jpsi.OutputVtxContainerName]
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % HIGG9D1_Jpsi.OutputVtxContainerName]
    StaticContent += ["xAOD::VertexContainer#%s" % HIGG9D1_Upsi.OutputVtxContainerName]
    StaticContent += ["xAOD::VertexAuxContainer#%sAux.-vxTrackAtVertex" % HIGG9D1_Upsi.OutputVtxContainerName]

    excludedVertexAuxData = "-vxTrackAtVertex.-MvfFitInfo.-isInitialized.-VTAV"
    StaticContent += ["xAOD::VertexContainer#SoftBVrtClusterTool_Tight_Vertices"]
    StaticContent += ["xAOD::VertexAuxContainer#SoftBVrtClusterTool_Tight_VerticesAux." + excludedVertexAuxData]
    StaticContent += ["xAOD::VertexContainer#SoftBVrtClusterTool_Medium_Vertices"]
    StaticContent += ["xAOD::VertexAuxContainer#SoftBVrtClusterTool_Medium_VerticesAux." + excludedVertexAuxData]
    StaticContent += ["xAOD::VertexContainer#SoftBVrtClusterTool_Loose_Vertices"]
    StaticContent += ["xAOD::VertexAuxContainer#SoftBVrtClusterTool_Loose_VerticesAux." + excludedVertexAuxData]

    # Extra CP content
    from DerivationFrameworkEGamma.PhotonsCPDetailedContent import PhotonsCPDetailedContent
    HIGG9D1SlimmingHelper.ExtraVariables += PhotonsCPDetailedContent

    from DerivationFrameworkEGamma.ElectronsCPDetailedContent import (ElectronsCPDetailedContent, GSFTracksCPDetailedContent, ElectronsAddAmbiguityContent)
    HIGG9D1SlimmingHelper.ExtraVariables += ElectronsCPDetailedContent
    HIGG9D1SlimmingHelper.ExtraVariables += GSFTracksCPDetailedContent
    HIGG9D1SlimmingHelper.ExtraVariables += ElectronsAddAmbiguityContent

    from DerivationFrameworkTau.TauJetsCPContent import TauJetsCPContent
    HIGG9D1SlimmingHelper.ExtraVariables += TauJetsCPContent

    from DerivationFrameworkTau.TauJets_LepRMCPContent import (TauJets_EleRMCPContent, TauJets_MuonRMCPContent)
    HIGG9D1SlimmingHelper.ExtraVariables += TauJets_EleRMCPContent
    HIGG9D1SlimmingHelper.ExtraVariables += TauJets_MuonRMCPContent

    StaticContent += ["xAOD::TauJetContainer#TauJets_MuonRM"]
    StaticContent += ["xAOD::TauJetAuxContainer#TauJets_MuonRMAux.-VertexedClusters"]
    StaticContent += ["xAOD::VertexContainer#TauSecondaryVertices_MuonRM"]
    StaticContent += ["xAOD::VertexAuxContainer#TauSecondaryVertices_MuonRMAux.-vxTrackAtVertex"]

    HIGG9D1SlimmingHelper.StaticContent = StaticContent

    HIGG9D1SlimmingHelper.ExtraVariables += [
        "AntiKt4EMTopoJets.ConeExclBHadronsFinal.ConeExclCHadronsFinal.GhostBHadronsFinal.GhostCHadronsFinal.GhostBHadronsFinalCount.GhostBHadronsFinalPt.GhostCHadronsFinalCount.GhostCHadronsFinalPt.IsoFixedCone5PtPUsub",
        "AntiKt4EMPFlowJets.ConeExclBHadronsFinal.ConeExclCHadronsFinal.GhostBHadronsFinal.GhostCHadronsFinal.GhostBHadronsFinalCount.GhostBHadronsFinalPt.GhostCHadronsFinalCount.GhostCHadronsFinalPt.GhostPartons.isJvtHS.isJvtPU.IsoFixedCone5PtPUsub",
        "InDetTrackParticles.TTVA_AMVFVertices.TTVA_AMVFWeights.eProbabilityHT.numberOfTRTHits.numberOfTRTOutliers",
        "EventInfo.GenFiltHT.GenFiltMET.GenFiltHTinclNu.GenFiltPTZ.GenFiltFatJ.HF_Classification.HF_SimpleClassification",
        "HLT_xAOD__TrigMissingETContainer_TrigEFMissingET.ex.ey",
        "HLT_xAOD__TrigMissingETContainer_TrigEFMissingET_mht.ex.ey"]

    # FTAG Xbb extra content
    extraList = []
    for tagger in ["GN2Xv02"]:
        for score in ["phbb", "phcc", "ptop", "pqcd"]:
            extraList.append(f"{tagger}_{score}")
    HIGG9D1SlimmingHelper.ExtraVariables += ["AntiKt10UFOCSSKSoftDropBeta100Zcut10Jets." + ".".join(extraList)]

    # Large-Radius jet regression extra content
    extraListReg = []
    modelName = "bJR10v00"
    for score in ["mass", "pt"]:
        extraListReg.append(f"{modelName}_{score}")
    HIGG9D1SlimmingHelper.ExtraVariables += ["AntiKt10UFOCSSKSoftDropBeta100Zcut10Jets." + ".".join(extraListReg)]

    # Truth content
    if flags.Input.isMC:
        from DerivationFrameworkMCTruth.MCTruthCommonConfig import addTruth3ContentToSlimmerTool
        addTruth3ContentToSlimmerTool(HIGG9D1SlimmingHelper)
        HIGG9D1SlimmingHelper.ExtraVariables += ["Electrons.TruthLink", "Muons.TruthLink", "Photons.TruthLink", "AntiKt4TruthDressedWZJets.IsoFixedCone5Pt"]

        AllVariables += ["TruthLHEParticles", "TruthHFWithDecayParticles", "TruthHFWithDecayVertices", "TruthCharm", "TruthPileupParticles", "InTimeAntiKt4TruthJets", "OutOfTimeAntiKt4TruthJets",
                         "TruthPrimaryVertices", "TruthEvents", "TruthParticles", "TruthVertices", "TruthElectrons", "TruthMuons", "TruthTaus"]

        from DerivationFrameworkMCTruth.MCTruthCommonConfig import AddTauAndDownstreamParticlesCfg
        acc.merge(AddTauAndDownstreamParticlesCfg(flags))
        AllVariables += ["TruthTausWithDecayParticles", "TruthTausWithDecayVertices"]

        HIGG9D1SlimmingHelper.SmartCollections += [
            "AntiKt4TruthDressedWZJets",
            "AntiKt4TruthWZJets",
            "AntiKt4TruthJets"
        ]

    # Extra isolation content
    EgammaExtraContent = [
        "ptcone20", "ptcone30", "ptcone40", "ptvarcone20", "ptvarcone30", "ptvarcone40", "topoetcone20", "topoetcone30",
        "neflowisol20", "neflowisol30", "neflowisol40",
        "ptvarcone20_Nonprompt_All_MaxWeightTTVA_pt500", "ptvarcone20_Nonprompt_All_MaxWeightTTVA_pt1000",
        "ptvarcone30_Nonprompt_All_MaxWeightTTVA_pt500", "ptvarcone30_Nonprompt_All_MaxWeightTTVA_pt1000",
        "ptvarcone40_Nonprompt_All_MaxWeightTTVA_pt500", "ptvarcone40_Nonprompt_All_MaxWeightTTVA_pt1000",
        "ptcone20_Nonprompt_All_MaxWeightTTVA_pt500", "ptcone20_Nonprompt_All_MaxWeightTTVA_pt1000",
        "ptcone30_Nonprompt_All_MaxWeightTTVA_pt500", "ptcone30_Nonprompt_All_MaxWeightTTVA_pt1000",
        "ptcone40_Nonprompt_All_MaxWeightTTVA_pt500", "ptcone40_Nonprompt_All_MaxWeightTTVA_pt1000",
        "topoetconecoreConeEnergyCorrection", "isoSelIsOK", "topoetcone20_CloseByCorr"
    ]

    ElectronsExtraContent = [".".join(["Electrons", "deltaPhiRescaled2", "deltaPhiFromLastMeasurement", "originalTrackParticle", "ptvarcone30_Nonprompt_All_MaxWeightTTVALooseCone_pt1000", "ptcone20_Nonprompt_All_MaxWeightTTVALooseCone_pt1000", "ptvarcone30_Nonprompt_All_MaxWeightTTVALooseCone_pt1000_CloseByCorr", "ptcone20_Nonprompt_All_MaxWeightTTVALooseCone_pt1000_CloseByCorr"] + EgammaExtraContent)]

    PhotonsExtraContent = [".".join(["Photons", "topoetcone40", "topoetcone40_CloseByCorr", "ptcone20_CloseByCorr"] + EgammaExtraContent)]

    MuonsExtraContent = [".".join([
        "Muons",
        "MeasEnergyLoss.MeasEnergyLossSigma.EnergyLossSigma.ParamEnergyLoss",
        "ParamEnergyLossSigmaMinus.ParamEnergyLossSigmaPlus.clusterLink.scatteringCurvatureSignificance",
        "deltaPhiRescaled2.deltaPhiFromLastMeasurement.scatteringNeighbourSignificance",
        "ptcone20.ptcone30.ptcone40.ptvarcone20.ptvarcone30.ptvarcone40.topoetcone30",
        "neflowisol20.neflowisol30.neflowisol40.ptvarcone20_Nonprompt_All_MaxWeightTTVA_pt500",
        "ptvarcone20_Nonprompt_All_MaxWeightTTVA_pt1000.ptvarcone30_Nonprompt_All_MaxWeightTTVA_pt500",
        "ptvarcone30_Nonprompt_All_MaxWeightTTVA_pt1000.ptvarcone40_Nonprompt_All_MaxWeightTTVA_pt500",
        "ptvarcone40_Nonprompt_All_MaxWeightTTVA_pt1000.ptcone20_Nonprompt_All_MaxWeightTTVA_pt500",
        "ptcone20_Nonprompt_All_MaxWeightTTVA_pt1000.ptcone30_Nonprompt_All_MaxWeightTTVA_pt500",
        "ptcone30_Nonprompt_All_MaxWeightTTVA_pt1000.ptcone40_Nonprompt_All_MaxWeightTTVA_pt500",
        "ptcone40_Nonprompt_All_MaxWeightTTVA_pt1000",
        "msInnerMatchChi2", "isoSelIsOK", "ptvarcone30_Nonprompt_All_MaxWeightTTVA_pt500_CloseByCorr",
        "ptvarcone30_Nonprompt_All_MaxWeightTTVA_pt1000_CloseByCorr", "neflowisol20_CloseByCorr", "topoetcone20_CloseByCorr"
    ])]

    HIGG9D1SlimmingHelper.ExtraVariables += ElectronsExtraContent
    HIGG9D1SlimmingHelper.ExtraVariables += PhotonsExtraContent
    HIGG9D1SlimmingHelper.ExtraVariables += MuonsExtraContent

    from IsolationSelection.IsolationSelectionConfig import setupIsoCloseBySlimmingVariables
    setupIsoCloseBySlimmingVariables(HIGG9D1SlimmingHelper)

    from LeptonTaggers.LeptonTaggersConfig import GetExtraPLITVariablesForDxAOD
    HIGG9D1SlimmingHelper.ExtraVariables += GetExtraPLITVariablesForDxAOD()

    HIGG9D1SlimmingHelper.AllVariables = AllVariables

    # Trigger content
    HIGG9D1SlimmingHelper.IncludeTriggerNavigation = False
    HIGG9D1SlimmingHelper.IncludeJetTriggerContent = False
    HIGG9D1SlimmingHelper.IncludeMuonTriggerContent = False
    HIGG9D1SlimmingHelper.IncludeEGammaTriggerContent = False
    HIGG9D1SlimmingHelper.IncludeTauTriggerContent = False
    HIGG9D1SlimmingHelper.IncludeEtMissTriggerContent = False
    HIGG9D1SlimmingHelper.IncludeBJetTriggerContent = False
    HIGG9D1SlimmingHelper.IncludeBPhysTriggerContent = False
    HIGG9D1SlimmingHelper.IncludeMinBiasTriggerContent = False
    # Compact b-jet trigger matching info
    HIGG9D1SlimmingHelper.IncludeBJetTriggerByYearContent = True

    # Trigger matching
    # Run 2
    if flags.Trigger.EDMVersion == 2:
        from DerivationFrameworkPhys.TriggerMatchingCommonConfig import AddRun2TriggerMatchingToSlimmingHelper
        AddRun2TriggerMatchingToSlimmingHelper(SlimmingHelper=HIGG9D1SlimmingHelper,
                                               OutputContainerPrefix="TrigMatch_",
                                               TriggerList=HIGG9D1TriggerListsHelper.Run2TriggerNamesTau)
        AddRun2TriggerMatchingToSlimmingHelper(SlimmingHelper=HIGG9D1SlimmingHelper,
                                               OutputContainerPrefix="TrigMatch_",
                                               TriggerList=HIGG9D1TriggerListsHelper.Run2TriggerNamesNoTau)
    # Run 3, or Run 2 with navigation conversion
    if flags.Trigger.EDMVersion == 3 or (flags.Trigger.EDMVersion == 2 and flags.Trigger.doEDMVersionConversion):
        from TrigNavSlimmingMT.TrigNavSlimmingMTConfig import AddRun3TrigNavSlimmingCollectionsToSlimmingHelper
        AddRun3TrigNavSlimmingCollectionsToSlimmingHelper(HIGG9D1SlimmingHelper)

    # L1 trigger objects
    from Campaigns.Utils import getDataYear
    if getDataYear(flags) >= 2024:
        # Run 3 with Phase I jet RoIs.
        from DerivationFrameworkPhys.TriggerMatchingCommonConfig import AddjFexRoIsToSlimmingHelper
        AddjFexRoIsToSlimmingHelper(SlimmingHelper=HIGG9D1SlimmingHelper)
    elif getDataYear(flags) >= 2015:
        # Run 2 and early Run 3, legacy L1 RoIs
        from DerivationFrameworkPhys.TriggerMatchingCommonConfig import AddLegacyL1JetRoIsToSlimmingHelper
        AddLegacyL1JetRoIsToSlimmingHelper(SlimmingHelper=HIGG9D1SlimmingHelper)

    # Output stream
    HIGG9D1ItemList = HIGG9D1SlimmingHelper.GetItemList()
    acc.merge(OutputStreamCfg(flags, "DAOD_HIGG9D1", ItemList=HIGG9D1ItemList, AcceptAlgs=["HIGG9D1Kernel"]))
    acc.merge(SetupMetaDataForStreamCfg(flags, "DAOD_HIGG9D1", AcceptAlgs=["HIGG9D1Kernel"], createMetadata=[MetadataCategory.CutFlowMetaData, MetadataCategory.TruthMetaData]))
    acc.printConfig(withDetails=True, summariseProps=True, onlyComponents=[], printDefaults=True)
    return acc
