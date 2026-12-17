# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#====================================================================
# DAOD_PHYSVALHI.py
# This defines DAOD_PHYSVALHI, an unskimmed DAOD format for
# Run 3 validation. It contains the variables and objects needed for
# heavy-ion physics validation tasks in ATLAS.
# It requires the flag PHYSVALHI in Derivation_tf.py
#====================================================================

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from DerivationFrameworkEGamma.ElectronsCPDetailedContent import GSFTracksCPDetailedContent
from AthenaConfiguration.Enums import MetadataCategory

# Main algorithm config
def PHYSVALHIKernelCfg(flags, name='PHYSVALHIKernel', **kwargs):
    """Configure the derivation framework driving algorithm (kernel) for PHYSVALHI"""
    acc = ComponentAccumulator()

    # Common augmentations
    from AthenaConfiguration.Enums import HIMode
    from DerivationFrameworkHI.HION7 import (
        PhysAugmentationsHION7Cfg,
        getDFJets,
        HION7GlobalAugmentationToolCfg,
        HION7JetAugmentationToolCfg,
    )

    acc.merge(PhysAugmentationsHION7Cfg(flags))
    if flags.Reco.HIMode != HIMode.UPC:
        acc.merge(getDFJets(flags))
    else:
        # Rebuild EMPFlow jets
        from DerivationFrameworkJetEtMiss.JetCommonConfig import JetCommonCfg
        acc.merge(JetCommonCfg(flags))
        from BTagging.FlavorTaggingConfig import FlavorTaggingCfg
        acc.merge(FlavorTaggingCfg(flags, "AntiKt4EMPFlowJets"))
        from FlavorTagDiscriminants.TrackLeptonConfig import TrackLeptonDecorationCfg
        acc.merge(TrackLeptonDecorationCfg(flags))


    globalAugmentationTool = acc.getPrimaryAndMerge(HION7GlobalAugmentationToolCfg(flags))
    augmentationTool=[globalAugmentationTool]
    if flags.Reco.HIMode is HIMode.HIP:
        jetAugmentationTool = acc.getPrimaryAndMerge(HION7JetAugmentationToolCfg(flags))
        augmentationTool.append(jetAugmentationTool)

    # Kernel algorithm
    DerivationKernel = CompFactory.DerivationFramework.DerivationKernel
    acc.addEventAlgo(DerivationKernel(name, AugmentationTools=augmentationTool))
    return acc


def PHYSVALHICfg(flags):

    acc = ComponentAccumulator()

    # Common augmentations
    JetColl = flags.HeavyIon.HIJetPrefix
    ExtraData  = []
    ExtraData += ['xAOD::JetContainer/'+JetColl+'AntiKt2HIJets']
    ExtraData += ['xAOD::JetContainer/'+JetColl+'AntiKt4HIJets']

    from AthenaCommon.CFElements import seqAND
    acc.addSequence( seqAND("PHYSVALHISequence") )
    acc.getSequence("PHYSVALHISequence").ExtraDataForDynamicConsumers = ExtraData
    acc.getSequence("PHYSVALHISequence").ProcessDynamicDataDependencies = True

    acc.merge(PHYSVALHIKernelCfg(flags, name="PHYSVALHIKernel"))

    # ============================
    # Define contents of the format
    # =============================
    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg
    from DerivationFrameworkCore.SlimmingHelper import SlimmingHelper

    PHYSVALHISlimmingHelper = SlimmingHelper("PHYSVALHISlimmingHelper", NamesAndTypes = flags.Input.TypedCollections, flags = flags)
    PHYSVALHISlimmingHelper.SmartCollections = ["EventInfo",
                                              "Electrons",
                                              "Photons",
                                              "Muons",
                                              "PrimaryVertices",
                                              "InDetTrackParticles",
                                              "AntiKt4EMTopoJets",
                                              "AntiKt4EMPFlowJets"]

    PHYSVALHISlimmingHelper.AllVariables =  ["EventInfo",
                                           "CaloSums",
                                           "ZdcModules",
                                           "ZdcSums",
                                           "Electrons", "ForwardElectrons",
                                           "Photons",
                                           "Muons", "CombinedMuonTrackParticles","ExtrapolatedMuonTrackParticles",
                                           "MuonSpectrometerTrackParticles","MSOnlyExtrapolatedMuonTrackParticles","MuonSegments",
                                           "PrimaryVertices",
                                           "InDetTrackParticles","InDetForwardTrackParticles",
                                           JetColl+"AntiKt2HIJets",
                                           JetColl+"AntiKt4HIJets",
                                           "AntiKt4EMTopoJets",
                                           "AntiKt4EMPFlowJets",
                                           "TruthParticles", "TruthEvents", "TruthVertices", "MuonTruthParticles", "egammaTruthParticles",
                                           "MuonTruthSegments",
                                           "TruthElectrons","TruthMuons","TruthPhotons","TruthTaus","TruthNeutrinos","TruthBSM","TruthTop","TruthBoson",
                                           "CaloCalTopoClusters", "EMOriginTopoClusters"
                                           ]


    if flags.Muon.scheduleActsReco:
        PHYSVALHISlimmingHelper.AllVariables += ["MsSegments"]

    excludedVertexAuxData = "-vxTrackAtVertex.-MvfFitInfo.-isInitialized.-VTAV"
    StaticContent = []
    StaticContent += ["xAOD::VertexContainer#SoftBVrtClusterTool_Tight_Vertices"]
    StaticContent += ["xAOD::VertexAuxContainer#SoftBVrtClusterTool_Tight_VerticesAux." + excludedVertexAuxData]
    StaticContent += ["xAOD::VertexContainer#SoftBVrtClusterTool_Medium_Vertices"]
    StaticContent += ["xAOD::VertexAuxContainer#SoftBVrtClusterTool_Medium_VerticesAux." + excludedVertexAuxData]
    StaticContent += ["xAOD::VertexContainer#SoftBVrtClusterTool_Loose_Vertices"]
    StaticContent += ["xAOD::VertexAuxContainer#SoftBVrtClusterTool_Loose_VerticesAux." + excludedVertexAuxData]

    PHYSVALHISlimmingHelper.StaticContent = StaticContent

    # Truth containers
    if flags.Input.isMC:
        PHYSVALHISlimmingHelper.AppendToDictionary = {'TruthEvents':'xAOD::TruthEventContainer','TruthEventsAux':'xAOD::TruthEventAuxContainer',
                                                    'MET_Truth':'xAOD::MissingETContainer','MET_TruthAux':'xAOD::MissingETAuxContainer',
                                                    'TruthElectrons':'xAOD::TruthParticleContainer','TruthElectronsAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthMuons':'xAOD::TruthParticleContainer','TruthMuonsAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthPhotons':'xAOD::TruthParticleContainer','TruthPhotonsAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthTaus':'xAOD::TruthParticleContainer','TruthTausAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthNeutrinos':'xAOD::TruthParticleContainer','TruthNeutrinosAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthBSM':'xAOD::TruthParticleContainer','TruthBSMAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthBoson':'xAOD::TruthParticleContainer','TruthBosonAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthTop':'xAOD::TruthParticleContainer','TruthTopAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthForwardProtons':'xAOD::TruthParticleContainer','TruthForwardProtonsAux':'xAOD::TruthParticleAuxContainer',
                                                    'BornLeptons':'xAOD::TruthParticleContainer','BornLeptonsAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthBosonsWithDecayParticles':'xAOD::TruthParticleContainer','TruthBosonsWithDecayParticlesAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthBosonsWithDecayVertices':'xAOD::TruthVertexContainer','TruthBosonsWithDecayVerticesAux':'xAOD::TruthVertexAuxContainer',
                                                    'TruthBSMWithDecayParticles':'xAOD::TruthParticleContainer','TruthBSMWithDecayParticlesAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthBSMWithDecayVertices':'xAOD::TruthVertexContainer','TruthBSMWithDecayVerticesAux':'xAOD::TruthVertexAuxContainer',
                                                    'TruthHFWithDecayParticles':'xAOD::TruthParticleContainer','TruthHFWithDecayParticlesAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthHFWithDecayVertices':'xAOD::TruthVertexContainer','TruthHFWithDecayVerticesAux':'xAOD::TruthVertexAuxContainer',
                                                    'TruthCharm':'xAOD::TruthParticleContainer','TruthCharmAux':'xAOD::TruthParticleAuxContainer',
                                                    'TruthPrimaryVertices':'xAOD::TruthVertexContainer','TruthPrimaryVerticesAux':'xAOD::TruthVertexAuxContainer',
                                                    'EMOriginTopoClusters':'xAOD::CaloClusterContainer', 'EMOriginTopoClustersAux':'xAOD::ShallowAuxContainer',
                                                    'LCOriginTopoClusters':'xAOD::CaloClusterContainer', 'LCOriginTopoClustersAux':'xAOD::ShallowAuxContainer'}

        from DerivationFrameworkMCTruth.MCTruthCommonConfig import addTruth3ContentToSlimmerTool
        addTruth3ContentToSlimmerTool(PHYSVALHISlimmingHelper)
        PHYSVALHISlimmingHelper.AllVariables += ['TruthHFWithDecayParticles','TruthHFWithDecayVertices','TruthCharm','TruthPileupEvents','TruthPileupParticles','InTimeAntiKt4TruthJets','OutOfTimeAntiKt4TruthJets']
        PHYSVALHISlimmingHelper.SmartCollections += ['AntiKt4TruthJets']

        if flags.Trigger.EDMVersion == 3:
            # Decorate Run 3 HLT jets with truth labels
            from DerivationFrameworkFlavourTag.FtagDerivationConfig import HLTJetFTagDecorationCfg
            acc.merge(HLTJetFTagDecorationCfg(flags))

        # End of isMC clause

    from DerivationFrameworkHI import ListSlimming
    PHYSVALHISlimmingHelper.ExtraVariables += ListSlimming.HION7BasicJetVars(JetColl)
    PHYSVALHISlimmingHelper.ExtraVariables += ["Electrons.TruthLink",
                                             "Muons.TruthLink",
                                             "Photons.TruthLink",
                                             "TruthPrimaryVertices.t.x.y.z"]
    PHYSVALHISlimmingHelper.ExtraVariables += GSFTracksCPDetailedContent


    # Trigger content
    PHYSVALHISlimmingHelper.IncludeTriggerNavigation          = True
    PHYSVALHISlimmingHelper.IncludeJetTriggerContent          = True
    PHYSVALHISlimmingHelper.IncludeMuonTriggerContent         = True
    PHYSVALHISlimmingHelper.IncludeEGammaTriggerContent       = True
    PHYSVALHISlimmingHelper.IncludeMinBiasTriggerContent      = True

    # Full trigger content (needed for T0-style monitoring)
    PHYSVALHISlimmingHelper.IncludeFullTriggerEDMLevel = "ESD"

    # Output stream
    PHYSVALHIItemList = PHYSVALHISlimmingHelper.GetItemList()
    HIJetRemovedBranches=ListSlimming.makeHIJetRemovedBranchList()
    jet_var_str = '.-'.join ([''] + HIJetRemovedBranches)
    jetRlist = flags.HeavyIon.Jet.RValues #Default [0.2,0.4]
    for jetR in jetRlist:
        output = ["xAOD::JetContainer#"+JetColl+"AntiKt"+str(jetR)+"HIJets",
                "xAOD::JetAuxContainer#"+JetColl+"AntiKt"+str(jetR)+"HIJetsAux.-PseudoJet"+jet_var_str]
        PHYSVALHIItemList += output

    acc.merge(OutputStreamCfg(flags, "DAOD_PHYSVALHI", ItemList=PHYSVALHIItemList, AcceptAlgs=["PHYSVALHIKernel"]))
    acc.merge(SetupMetaDataForStreamCfg(flags, "DAOD_PHYSVALHI", AcceptAlgs=["PHYSVALHIKernel"], createMetadata=[MetadataCategory.CutFlowMetaData]))

    return acc

