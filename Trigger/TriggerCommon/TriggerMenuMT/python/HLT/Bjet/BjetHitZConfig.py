# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Hit-based per-jet z regression (HitZ) and preselections for the b-jet trigger.

Runs in a step of its own over the jet super-RoI, and before any tracking.

Hits (clusters converted to xAOD objects) or ACTS SPs are cleaned, decorated with 
beamspot-relative coordinates, associated to the jets in a wedge, merged and truncated, 
then passed to an ONNX regression.
"""

from AthenaCommon.Logging import logging
log = logging.getLogger(__name__)

from AthenaConfiguration.AthConfigFlags import AthConfigFlags
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

# HitsLoader in FlavorTagInference resolves the hits by this decoration name and
# does not honour variableRemapping, so it is not free to choose
HIT_ASSOCIATION: str = 'hitsAssociatedWithJet'

# The wedge and the hit budget have to match what the network was trained with
MAX_HITS: int = 700

# HitZ runs before the menu's JetViewAlg, so it applies its own acceptance
MIN_JET_PT: float = 20e3
MAX_ABS_JET_ETA: float = 4.0

# Map the MDN output names onto the (z, sigma) pair the menu side expects
Z_DECOR: str = 'HitZ_z0'
SIGMA_DECOR: str = 'HitZ_z0_sigma'

OUTPUT_REMAP: dict[str, str] = {
    'HitZV01_TruthJetPVz': Z_DECOR,
    'HitZV01_TruthJetPVz_stddev': SIGMA_DECOR,
}


def hitClusterCnvCfg(flags: AthConfigFlags) -> ComponentAccumulator:
    """xAOD converters for the in-view Si clusters."""
    if flags.Trigger.useActsTracking:
        raise ValueError('ACTS tracking does not support cluster -> xAOD conversion. Use space points instead!')

    ca = ComponentAccumulator()

    from InDetConfig.InDetPrepRawDataToxAODConfig import (
        ITkPixelPrepDataToxAODCfg,
        ITkStripPrepDataToxAODCfg,
    )
    # Both converters write far more than HitZ reads. All the pipeline needs is
    # the global position (the network eats beamspot-relative coordinates built
    # from it), bec (the barrel/endcap split in the association) and, on the
    # pixel side, the three goodness flags. The rest is switched off:
    #   - WriteRDOinformation pulls the per-RDO charge calibration on the pixel
    #     side and builds an Identifier->RDO map over the whole strip RDO
    #     container on the strip side, once per event.
    #   - WriteExtendedPRDinformation adds four module-geometry lookups per
    #     cluster.
    # WriteModuleStatus keeps hasBSError/DCSState, which used to be reachable
    # only through WriteRDOinformation.
    pixelSlimming = {}
    stripSlimming = {}
    if flags.Trigger.Jet.hitZSlimConverters:
        pixelSlimming = dict(WriteRDOinformation=False,
                             WriteExtendedPRDinformation=False,
                             WriteModuleStatus=True)
        stripSlimming = dict(WriteRDOinformation=False)

    ca.merge(ITkPixelPrepDataToxAODCfg(
        flags,
        SiClusterContainer='ITkTrigPixelClusters',
        OutputClusterContainer='PixelClusters',
        WriteNNinformation=False,
        UseTruthInfo=False,
        **pixelSlimming,
    ))

    ca.merge(ITkStripPrepDataToxAODCfg(
        flags,
        SiClusterContainer='ITkTrigStripClusters',
        # SCT_PrepDataToxAOD spells its xAOD output differently to the pixel one
        SctxAodContainer='StripClusters',
        UseTruthInfo=False,
        **stripSlimming,
    ))

    # PixelPrepDataToxAOD writes these through the AUXDATA macro rather than a
    # WriteDecorHandleKey, so the scheduler cannot see them without a nudge
    ca.getEventAlgo('ITkPixelPrepDataToxAOD').ExtraOutputs = [
        ('xAOD::TrackMeasurementValidationContainer',
         f'StoreGateSvc+PixelClusters.{decor}')
        for decor in ['isFake', 'hasBSError', 'DCSState']
    ]

    return ca


def hitAssociationDataObjID(inputJets: str) -> tuple[str, str]:
    """The merged association, as the scheduler has to be told to see it."""
    return ('xAOD::BaseContainer', f'StoreGateSvc+{inputJets}.{HIT_ASSOCIATION}')


def hitAssociationCfg(baseFlags: AthConfigFlags, inputJets: str, signature: str,
                        maxHits: int = MAX_HITS,
                        minJetPt: float = MIN_JET_PT,
                        maxAbsJetEta: float = MAX_ABS_JET_ETA) -> ComponentAccumulator:
    """Clean, decorate and associate the Pixel and Strip hits to the jets."""

    from TrigInDetConfig.utils import getFlagsForActiveConfig
    flags = getFlagsForActiveConfig(baseFlags, signature, log)

    ca = ComponentAccumulator()

    from BeamSpotConditions.BeamSpotConditionsConfig import BeamSpotCondAlgCfg
    ca.merge(BeamSpotCondAlgCfg(flags))

    if flags.Trigger.useActsTracking:
        pixel_hits = f'ITkPixelSpacepoints_{signature}'
        strip_hits = f'ITkStripSpacepoints_{signature}'

        CleanHitDecoratorAlg = None
        HitBeamSpotDataDecoratorAlg = CompFactory.FlavorTagDiscriminants.ACTSHitBeamSpotDataDecoratorAlg
        JetHitAssociationAlg = CompFactory.FlavorTagDiscriminants.ACTSJetHitAssociationAlg
        HitsSelectorAlg = CompFactory.FlavorTagDiscriminants.ACTSHitsSelectorAlg
    else:
        # Support for legacy tracking, during development and validation. To be removed.
        pixel_hits = 'PixelClusters'
        strip_hits = 'StripClusters'

        CleanHitDecoratorAlg = CompFactory.FlavorTagDiscriminants.CleanHitDecoratorAlg
        HitBeamSpotDataDecoratorAlg = CompFactory.FlavorTagDiscriminants.HitBeamSpotDataDecoratorAlg
        JetHitAssociationAlg = CompFactory.FlavorTagDiscriminants.JetHitAssociationAlg
        HitsSelectorAlg = CompFactory.FlavorTagDiscriminants.HitsSelectorAlg


    for label, hits in [('Pixel', pixel_hits), ('Strip', strip_hits)]:
        if CleanHitDecoratorAlg is not None:
            # The CleanHitDecoratorAlg does not support ACTS SPs
            ca.addEventAlgo(
                CleanHitDecoratorAlg(
                    name=f'HitsCleanHit{label}_{signature}',
                    hitContainer=hits,
                    isSCT=label == 'Strip',
                    DoOverlapRemoval=False,
                ))

        ca.addEventAlgo(
            HitBeamSpotDataDecoratorAlg(
                name=f'HitsBeamSpotDeco{label}_{signature}',
                hitContainer=hits,
                beamSpotKey='BeamSpotData',
            ))

        ca.addEventAlgo(
            JetHitAssociationAlg(
                name=f'JetHitAssociation{label}_{signature}',
                jetContainer=inputJets,
                hitContainer=hits,
                hitAssociation=f'{HIT_ASSOCIATION}{label}',
                dphiHitToJet=flags.Tracking.ActiveConfig.phiHalfWidth,
                detaHitToJet=flags.Tracking.ActiveConfig.etaHalfWidth,
                dzHitToVertex=flags.Trigger.InDetTracking.RoiZedWidthDefault,
                minJetPt=minJetPt,
                maxAbsJetEta=maxAbsJetEta,
                # truncation happens downstream, on the merged collection
                maxHits=0,
            ))

    ca.addEventAlgo(
        HitsSelectorAlg(
            name=f'HitsSelector_{signature}',
            jetContainer=inputJets,
            # declared against jetContainer as parent, so no container prefix
            PixelAssociation=f'{HIT_ASSOCIATION}Pixel',
            SCTAssociation=f'{HIT_ASSOCIATION}Strip',
            hitAssociation=HIT_ASSOCIATION,
            pixelHitContainer=pixel_hits,
            SCTHitContainer=strip_hits,
            maxHits=maxHits,
            # HitsLoader reads this back through a bare ConstAccessor, so the
            # scheduler needs the edge to the tagger drawn by hand
            ExtraOutputs=[hitAssociationDataObjID(inputJets)],
        ))
    return ca


def hitZInferenceCfg(flags: AthConfigFlags, inputJets: str, nnFile: str, remap: dict[str, str] | None = None) -> ComponentAccumulator:
    """Run the HitZ regression, mirroring the dl2_configs entries next door."""
    ca = ComponentAccumulator()

    # GNNTool builds its own CPU session unless it is given a sharing service;
    # the service is the only place the execution provider can be chosen
    nnSvc = CompFactory.FlavorTagInference.NNSharingOnnxSvc(
        'HitZNNSharingOnnxSvc',
        executionProvider=flags.Trigger.Jet.hitZExecutionProvider,
        deviceId=flags.Trigger.Jet.hitZDeviceId,
        useTF32=flags.Trigger.Jet.hitZUseTF32,
    )
    ca.addService(nnSvc)

    ca.addEventAlgo(
        CompFactory.FlavorTagInference.JetTagDecoratorAlg(
            name='HitZJetTagAlg',
            container=inputJets,
            electronContainer='',
            # the network reads hits, not tracks, so it declares no track
            # inputs and needs no constituent container
            constituentContainer='',
            decorator=CompFactory.FlavorTagInference.GNNTool(
                name='HitZGNNTool',
                nnFile=nnFile,
                variableRemapping=OUTPUT_REMAP if remap is None else remap,
                defaultZeroTracks=True,
                nnSharingService=nnSvc,
            ),
            ExtraInputs=[hitAssociationDataObjID(inputJets)],
        ))
    return ca


def hitZTaggingCfg(flags: AthConfigFlags, inputJets: str) -> ComponentAccumulator:
    """Hit pre-processings, Jet-Hit association, and inferences."""

    if not flags.Detector.GeometryITk:
        raise ValueError('HitZ is configured for ITk (Run 4) only')

    nnFile = flags.Trigger.Jet.hitZNetwork
    if not nnFile:
        raise ValueError(
            'A HitZ chain is configured but Trigger.Jet.hitZNetwork is empty. '
            'Point it at a HitZ ONNX file resolvable by PathResolver.')

    ca = ComponentAccumulator()

    # This is running in views, so we need to provide the copy of the jet container
    # we are going to process and decorate with hits and the inference scores
    ca.addEventAlgo(CompFactory.AthViews.ViewDataVerifier(
        name=f'VDV_{inputJets}',
        DataObjects={('xAOD::JetContainer', f'StoreGateSvc+{inputJets}')},
    ))

    if not flags.Trigger.useActsTracking:
        ca.merge(hitClusterCnvCfg(flags))

    ca.merge(hitAssociationCfg(flags, inputJets, signature='jetSuperHitZ'))

    ca.merge(hitZInferenceCfg(flags, inputJets, nnFile))

    return ca
