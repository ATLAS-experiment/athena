# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
# ====================================================================
# HIONHPOD.py
# Authors: Mariana Vivas <mariana.vivas.albornoz@cern.ch>, Ryan Jackson <r.d.jackson@cern.ch>
# Application: Open Data
# ====================================================================
# Derivation for the heavy ion hard probes Open Data release.

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import MetadataCategory


def HIONHPODGlobalAugmentationToolCfg(flags):
    """Global augmentation for track-based and calorimeter-based event-level information: Track multiplicity, 
    calorimeter energy sums and flow vectors"""
    acc = ComponentAccumulator()

    # Configure the augmentation tool
    augmentation_tool = CompFactory.DerivationFramework.HIGlobalAugmentationTool(name="HIONHPODAugmentationTool",
                                                                                 nHarmonic=5)  # to capture higher-order harmonics for anisotropic flow
    acc.addPublicTool(augmentation_tool, primary=True)

    return acc


def HIONHPODCentralityAugmentationToolCfg(flags):
    """Centrality augmentation: attaches centrality percentile boundaries to each event based on the measured FCal energy"""
    acc = ComponentAccumulator()

    # Configure centrality tool
    HICentralityDecorator = CompFactory.DerivationFramework.HICentralityDecorationTool(name="HIONHPODCentralityTool")

    # Add centrality tools to the ComponentAccumulator
    acc.addPublicTool(HICentralityDecorator, primary=True)

    return acc

def HIONHPODTruthCfg(flags):
    """Configure the truth collections for HIONHPOD. Standard truth collections throw errors when attempting to
    build pre-existing truth jet containers."""
    acc = ComponentAccumulator()

    from DerivationFrameworkMCTruth.MCTruthCommonConfig import (
        TruthClassificationAugmentationsCfg,
        AddMiniTruthCollectionLinksCfg,
        AddTruthMETCfg
    )

    acc.merge(TruthClassificationAugmentationsCfg(flags))
    acc.merge(AddTruthMETCfg(flags))

    from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import (
        DFCommonTruthElectronToolCfg,
        DFCommonTruthMuonToolCfg,
        DFCommonTruthPhotonToolCfg,
        DFCommonTruthNeutrinoToolCfg,
        DFCommonTruthTopToolCfg,
        DFCommonTruthBottomToolCfg,
        DFCommonTruthBosonToolCfg
    )
    tools = [
        acc.getPrimaryAndMerge(tool(flags)) for tool in (
            DFCommonTruthElectronToolCfg, DFCommonTruthMuonToolCfg,
            DFCommonTruthPhotonToolCfg, DFCommonTruthNeutrinoToolCfg,
            DFCommonTruthTopToolCfg, DFCommonTruthBottomToolCfg,
            DFCommonTruthBosonToolCfg
        )
    ]

    # Create truth collections
    acc.addEventAlgo(CompFactory.DerivationFramework.CommonAugmentation(
        name="HIONHPODTruthCollectionsKernel",
        AugmentationTools=tools
    ))
    # Populate truth links
    acc.merge(AddMiniTruthCollectionLinksCfg(flags))

    return acc

def HIONHPODKernelCfg(flags, name='HIONHPODKernel', **kwargs):
    """Configure the derivation framework driving algorithm (kernel)"""
    acc = ComponentAccumulator()
    GeV = 1e3  # GeV -> MeV conversion factor

    # ====================================================================
    # HIONPOD Augmentations
    # ====================================================================

    augmentationTools = []

    # Merge the augmentation tools to the ComponetAccumlator
    augmentationTools.append(acc.getPrimaryAndMerge(
        HIONHPODGlobalAugmentationToolCfg(flags)
    ))

    augmentationTools.append(acc.getPrimaryAndMerge(
        HIONHPODCentralityAugmentationToolCfg(flags)
    ))

    if flags.Input.isMC:
        acc.merge(HIONHPODTruthCfg(flags))

    # ====================================================================
    # Thinning
    # ====================================================================

    thinningTools = []

    from DerivationFrameworkInDet.InDetToolsConfig import (
        MuonTrackParticleThinningCfg,
        EgammaTrackParticleThinningCfg
    )
    from InDetTrackSelectionTool.InDetTrackSelectionToolConfig import (
        InDetTrackSelectionTool_HITight_Cfg
    )

    HITightTrackSelector = acc.addPublicTool(acc.popToolsAndMerge(InDetTrackSelectionTool_HITight_Cfg(
        flags,
        name="HIONHPODTrackSelectionToolTight",
        minPt=10 * GeV
    )))

    thinningTools.append(acc.addPublicTool(
        CompFactory.DerivationFramework.HITrackParticleThinningTool(
            name="HIONHPODTrackThinningTool",
            PrimaryVertexKey="PrimaryVertices",
            PrimaryVertexSelection="sumPt2",
            TrackSelectionTool=HITightTrackSelector,
            StreamName=kwargs["StreamName"]
        )
    ))

    for jetKey in ("AntiKt2HIJets", "AntiKt4HIJets"):
        thinningTools.append(acc.addPublicTool(
            CompFactory.DerivationFramework.HIJetTrackParticleThinningTool(
                name=f"HIONHPOD{jetKey}TrackThinningTool",
                PrimaryVertexKey="PrimaryVertices",
                PrimaryVertexSelection="sumPt2",
                JetKey=jetKey,
                TrackSelectionTool=HITightTrackSelector,
                StreamName=kwargs["StreamName"]
            )
        ))

    # Muon thinning
    thinningTools.append(acc.getPrimaryAndMerge(
        MuonTrackParticleThinningCfg(
            flags,
            name="HIONHPODMuonThinningTool",
            StreamName=kwargs['StreamName'],
            MuonKey="Muons",
            InDetTrackParticlesKey="InDetTrackParticles"
        )
    ))

    # Electron/photon thinning
    egamma_thinning_config = {
        "Electrons": {
        },
        "Photons": {
            "GSFConversionVerticesKey": "GSFConversionVertices"
        }
    }
    for egammaKey in egamma_thinning_config:
        thinningTools.append(acc.getPrimaryAndMerge(
            EgammaTrackParticleThinningCfg(
                flags,
                name=f"HIONHPOD{egammaKey}ThinningTool",
                StreamName=kwargs["StreamName"],
                SGKey=egammaKey,
                **egamma_thinning_config[egammaKey]
            )
        ))

    # TruthPhotons thinning
    if flags.Input.isMC:
        from DerivationFrameworkMCTruth.TruthDerivationToolsConfig import GenericTruthThinningCfg
        thinningTools.append(acc.getPrimaryAndMerge(
            GenericTruthThinningCfg(
                flags,
                name="HIONHPODTruthPhotonsThinningTool",
                StreamName=kwargs["StreamName"],
                ParticlesKey="TruthPhotons",
                ParticleSelectionString="TruthPhotons.pt > 5*GeV"
            )
        ))

    acc.addEventAlgo(CompFactory.DerivationFramework.DerivationKernel(
        name,
        AugmentationTools=augmentationTools,
        ThinningTools=thinningTools
    ))

    return acc


def HIONHPODCfg(flags):
    acc = ComponentAccumulator()
    acc.merge(HIONHPODKernelCfg(flags, name="HIONHPODKernel", StreamName="StreamDAOD_HIONHPOD"))

    # ====================================================================
    # Slimming
    # ====================================================================

    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg

    from DerivationFrameworkCore.SlimmingHelper import SlimmingHelper

    HIONHPODSlimmingHelper = SlimmingHelper("HIONHPODSlimmingHelper", NamesAndTypes=flags.Input.TypedCollections, flags=flags)

    # ListSlimming details all variable slimming configurations
    from DerivationFrameworkHI import ListSlimming

    # Smart collections: Empty
    HIONHPODSlimmingHelper.SmartCollections = ListSlimming.HIONHPODSmartCollections()

    # All variables: CaloSums
    HIONHPODSlimmingHelper.AllVariables += ListSlimming.HIONHPODAllVariables()

    # Extra variables: The bulk of the derivation. See ListSlimming.py for branches
    HIONHPODSlimmingHelper.ExtraVariables += ListSlimming.HIONHPODExtraVariablesAll()
    HIONHPODSlimmingHelper.ExtraVariables += ListSlimming.HIONHPODExtraVariablesJets()

    # Add truth information to Monte Carlo samples
    if flags.Input.isMC:
        HIONHPODSlimmingHelper.ExtraVariables += ListSlimming.HIONHPODExtraTruthVariables()
        HIONHPODSlimmingHelper.ExtraVariables += ListSlimming.HIONHPODExtraTruthVariablesJets()
        HIONHPODSlimmingHelper.AllVariables += ListSlimming.HIONHPODAllTruthVariables()

    HIONHPODItemList = HIONHPODSlimmingHelper.GetItemList()

    acc.merge(OutputStreamCfg(flags, "DAOD_HIONHPOD", ItemList=HIONHPODItemList, AcceptAlgs=["HIONHPODKernel"]))
    acc.merge(SetupMetaDataForStreamCfg(flags, "DAOD_HIONHPOD", AcceptAlgs=["HIONHPODKernel"], createMetadata=[MetadataCategory.CutFlowMetaData]))

    return acc
