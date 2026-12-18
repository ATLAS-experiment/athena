# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""ITk ACTS GPU tracking split between a client and a GPU server

The client sends the pixel bytestream (encoded from the pixel RDOs) and the
strip cells (converted from the strip RDOs on the host). The server decodes the
pixel bytestream on the GPU, appends the strip cells, and runs one of the GPU
pipelines with the device EDM converters; what it returns depends on the
pipeline, and the client finishes the reconstruction up to the xAOD
TrackParticles:

- g080: device clusterization. The server returns the traccc measurements; the
  client converts them to xAOD clusters and runs the host seeding and CKF.

- g180: device clusterization and GBTS seeding, with the seed parameters
  estimated on the device. The server returns the traccc measurements and the
  packed seed parameters (parameters + seed measurement indices); the client
  converts both and runs the host CKF from initial track parameters.

- g230: device clusterization, GBTS seeding and CKF. The server returns the
  traccc measurements and tracks; the client converts both to xAOD.

Everything the client gets back lives in host memory, so the client needs no
GPU: its traccc converters are configured with host-only tools.
"""

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import FlagEnum
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthRemoteExecCore.RemoteExecFragments import (
    REMOTE_EXEC_REQUEST_KEY,
    RemoteExecTop,
    RequestAlg,
)


class Pipeline(FlagEnum):
    """Which part of the ITk ACTS tracking runs on the server's GPU"""

    G080 = "g080"  # clusterization
    G180 = "g180"  # clusterization, seeding, seed parameters
    G230 = "g230"  # clusterization, seeding, track finding


#: Keys of the collections that cross, and of the device collections on the server
BYTESTREAM_KEY = "bytestream"
STRIP_CELLS_KEY = "RemoteExecStripCells"
CELLS_KEY = "TracccCellCollection"
MEASUREMENTS_KEY = "TracccMeasurementCollection"
CLUSTERS_KEY = "TracccClusterCollection"
SPACEPOINTS_KEY = "TracccPixelSpacepointCollection"
SEEDS_KEY = "TracccPixelSeedCollection"
TRACK_PARAMS_KEY = "TracccTrackParameterCollection"
PACKED_TRK_PARAMS_KEY = f"{SEEDS_KEY}PackedTrkParams"
TRACKS_KEY = "TracccTrackCollection"

#: Host keys on the client, as in ITkActsDeviceTrackRecoCfg
PIXEL_CLUSTERS = "ITkPixelClusters"
STRIP_CLUSTERS = "ITkStripClusters"
PIXEL_SPACEPOINTS = "ITkPixelSpacePoints"
MEAS_TO_PIXEL_SP = "ITkTracccMeasToPixelSP"
MEAS_TO_STRIP_CL = "ITkTracccMeasToStripCl"
SEED_PARAMETERS = "ITkTracccSeedParameters"
SEED_MEASUREMENTS = "ITkTracccSeedMeasurements"
GEO_ID_MAPPING = "TracccGeometryIdMapping"
TRACK_PARTICLES = "InDetTrackParticles"


def fragmentName(pipeline: Pipeline) -> str:
    return f"RemoteExecSeqItk{pipeline.name}"


# ---------------------------------------------------------------------------
# Flags
# ---------------------------------------------------------------------------


def ItkSplitFlags(flags, pipeline: Pipeline):
    """Set the flags of @c pipeline, as in runReco_<pipeline>_FS.sh, on an
    unlocked container. Both jobs need the same flags: the client configures
    the server's payload too, to learn what crosses."""
    from ActsConfig.ActsConfigFlags import HostCKFInput, SeedingStrategy
    from InDetConfig.ConfigurationHelpers import OnlyTrackingPreInclude

    OnlyTrackingPreInclude(flags)
    flags.Detector.EnableHGTD = False
    flags.Tracking.doTruth = False  # the pixel cells only exist on the server
    flags.Tracking.doPixelDigitalClustering = True
    flags.Tracking.ITkActsPass.useITkStripSeeding = False
    flags.Acts.TrackingGeometry.BuildDetrayGeometry = True
    flags.Acts.doLargeRadius = False
    # The Trk::Track conversion needs the RDO lists of the clusters, which are
    # only filled when the clusters are converted with their cells
    flags.Acts.doxAODToTrkConversion = False
    flags.Acts.Gbts.connectionTable = "binTables_ITK_RUN4_intraLayerLinks.txt"

    flags.Acts.Device.doClusterization = True
    if pipeline is Pipeline.G080:
        flags.Tracking.ITkActsPass.PixelSeedingStrategy = SeedingStrategy.Gbts
    else:
        flags.Acts.Device.doSeeding = True
        flags.Acts.Device.seedingStrategy = SeedingStrategy.Gbts
    if pipeline is Pipeline.G180:
        flags.Acts.Device.hostCKFInput = HostCKFInput.TrackParameters
    if pipeline is Pipeline.G230:
        flags.Acts.Device.doTrackReconstruction = True


def ItkSplitActiveFlags(flags):
    """The primary ACTS pass as the active tracking configuration"""
    return flags.cloneAndReplace("Tracking.ActiveConfig", "Tracking.ITkActsPass")


# ---------------------------------------------------------------------------
# Server
# ---------------------------------------------------------------------------


def ItkSplitServerPayloadCfg(flags, pipeline: Pipeline) -> ComponentAccumulator:
    """What the server runs per request: pixel bytestream + strip cells in,
    device collections, host-resident packed seed parameters out."""
    from ActsGPUDataPreparation.ActsGPUDataPreparationConfig import (
        DeviceClusterizationAlgCfg,
        DeviceSPFormationAlgCfg,
    )
    from ActsGPUGeometry.ActsGPUGeometryConfig import (
        DeviceDetectorDescriptionCondAlgCfg,
    )
    from AthRemoteExecCodecsGpu.PixelBytestreamConfig import (
        PixelBytestreamStripCellsToDeviceCfg,
    )

    acc = ComponentAccumulator()
    acc.merge(DeviceDetectorDescriptionCondAlgCfg(flags))

    acc.merge(
        PixelBytestreamStripCellsToDeviceCfg(
            flags,
            bytestreamKey=BYTESTREAM_KEY,
            stripCellsKey=STRIP_CELLS_KEY,
            outputKey=CELLS_KEY,
        )
    )
    acc.merge(
        DeviceClusterizationAlgCfg(
            flags,
            InputTracccCells=CELLS_KEY,
            OutputTracccMeasurements=MEASUREMENTS_KEY,
            OutputTracccClusters=CLUSTERS_KEY,
            RetrieveClusterCells=False,
        )
    )
    if pipeline is Pipeline.G080:
        return acc

    from ActsGPUMagField.ActsGPUMagFieldConfig import JSONDeviceMagFieldProviderSvcCfg
    from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import (
        DeviceGBTSSeedingAlgCfg,
        DeviceTrkParamEstimationAlgCfg,
    )

    acc.merge(
        DeviceSPFormationAlgCfg(
            flags,
            name="DeviceSPFormationAlg",
            InputTracccMeasurements=MEASUREMENTS_KEY,
            OutputTracccPixelSpacepoints=SPACEPOINTS_KEY,
        )
    )
    acc.merge(
        DeviceGBTSSeedingAlgCfg(
            flags,
            name="DeviceGBTSSeedingAlg",
            InputTracccPixelSpacepoints=SPACEPOINTS_KEY,
            InputTracccMeasurements=MEASUREMENTS_KEY,
            OutputTracccPixelSeeds=SEEDS_KEY,
        )
    )
    acc.merge(
        JSONDeviceMagFieldProviderSvcCfg(
            flags,
            DeviceMagFieldObjectName="TracccMagneticField",
            HostMagFieldObjectName="TracccHostMagField",
        )
    )

    estimation = dict(
        InputTracccSpacepoints=SPACEPOINTS_KEY,
        InputTracccMeasurements=MEASUREMENTS_KEY,
        InputTracccSeeds=SEEDS_KEY,
        InputTracccMagField="TracccMagneticField",
        OutputTracccTrackParameters=TRACK_PARAMS_KEY,
    )

    if pipeline is Pipeline.G180:
        # The host CKF starts from inital track parameters: give them the initial
        # covariance of the CPU parameter estimation
        cpuTpe = CompFactory.ActsTrk.TrackParamsEstimationTool
        estimation.update(
            {
                name: cpuTpe.getDefaultProperty(name)
                for name in (
                    "sigmaLoc0",
                    "sigmaLoc1",
                    "sigmaPhi",
                    "sigmaTheta",
                    "sigmaQOverP",
                    "sigmaT0",
                    "initialSigmaPtRel",
                )
            },
            sigmaQOverPt=0.0,  # the CPU tool has no q/pt term
            initialVarInflation=flags.Acts.initialVarInflation,
        )
        acc.merge(DeviceTrkParamEstimationAlgCfg(flags, **estimation))

        # Packed on the device and copied to the host: what crosses
        from ActsGPUEventCnv.ActsGPUEventCnvConfig import (
            TracccTrkParamDeviceConverterAlgCfg,
        )

        acc.merge(
            TracccTrkParamDeviceConverterAlgCfg(
                flags,
                InputTrackParameters=TRACK_PARAMS_KEY,
                InputSpacepoints=SPACEPOINTS_KEY,
                InputSeeds=SEEDS_KEY,
                OutputPackedTrkParams=PACKED_TRK_PARAMS_KEY,
            )
        )
        return acc

    from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import (
        DeviceTrackFindingAlgCfg,
    )

    # Give device track finding same parameters as host CKF, as in ITkActsDeviceTrackRecoCfg
    acc.merge(DeviceTrkParamEstimationAlgCfg(flags, **estimation))
    acc.merge(
        DeviceTrackFindingAlgCfg(
            flags,
            InputTracccMeasurements=MEASUREMENTS_KEY,
            InputTracccMagField="TracccMagneticField",
            InputTracccTrackParameters=TRACK_PARAMS_KEY,
            InputTracccDetectorGeometry="TracccDeviceDetectorGeometry",
            OutputTracccTracks=TRACKS_KEY,
            maxTrackCandidatesPerTrack = 32,
            chi2Max = flags.Tracking.ActiveConfig.Xi2maxSigma[0]**2
        )
    )
    return acc


def _hostTools():
    """Plain host memory resource and copy: no GPU needed"""
    return (
        CompFactory.AthDevice.HostMemoryResourceTool(),
        CompFactory.AthDevice.HostCopyTool(),
    )


def ItkSplitTopCfg(flags, pipeline: Pipeline) -> RemoteExecTop:
    """The remote sequence of @c pipeline and what crosses it"""
    from AthDeviceComps.AthDeviceCompsConfig import (
        CopyToolCfg,
        HostMemoryResourceToolCfg,
    )
    from AthRemoteExecCodecs.Codecs import ByteStream
    from AthRemoteExecCodecsGpu.Codecs import (
        TracccCells,
        TracccMeasurements,
        TracccTracks,
        TracccTrkParams,
    )

    payload = ItkSplitServerPayloadCfg(flags, pipeline)

    # Host collections at both ends
    hostMR, hostCopy = _hostTools()
    stripCells = TracccCells(
        encodeHostMR=hostMR,
        encodeCopyTool=hostCopy,
        decodeHostMR=hostMR,
        decodeCopyTool=hostCopy,
    )

    # Device collections encoded on the server, decoded into host memory on the client
    def fromDevice():
        hostMR, hostCopy = _hostTools()
        return dict(
            encodeHostMR=payload.popToolsAndMerge(HostMemoryResourceToolCfg(flags)),
            encodeCopyTool=payload.popToolsAndMerge(CopyToolCfg(flags)),
            decodeHostMR=hostMR,
            decodeCopyTool=hostCopy,
        )

    outputs = [MEASUREMENTS_KEY]
    boundaries = {
        # The client's raw event only holds the pixel ROBs
        BYTESTREAM_KEY: ByteStream(),
        STRIP_CELLS_KEY: stripCells,
        MEASUREMENTS_KEY: TracccMeasurements(**fromDevice()),
    }
    if pipeline is Pipeline.G180:
        outputs.append(PACKED_TRK_PARAMS_KEY)
        boundaries[PACKED_TRK_PARAMS_KEY] = TracccTrkParams()
    elif pipeline is Pipeline.G230:
        outputs.append(TRACKS_KEY)
        boundaries[TRACKS_KEY] = TracccTracks(**fromDevice())

    remote = RemoteExecTop()
    remote.add(
        fragmentName(pipeline),
        payload,
        outputs=outputs,
        boundaries=boundaries,
        inputs=[BYTESTREAM_KEY, STRIP_CELLS_KEY],
    )
    return remote


def ItkSplitServerCfg(flags, pipeline: Pipeline, **kwargs) -> ComponentAccumulator:
    """The server job: serves the remote sequence of @c pipeline.
    @c kwargs go to the RemoteExecHiveEventLoopMgr (Port, PortFile, ...)."""
    if flags.Concurrency.NumThreads < 1:
        raise ValueError("ItkSplitServerCfg needs Concurrency.NumThreads >= 1")

    cfg = MainServicesCfg(flags)
    cfg.setAppProperty(
        "EventLoop",
        "AthRemoteExec::RemoteExecHiveEventLoopMgr/RemoteExecHiveEventLoopMgr",
        overwrite=True,
    )
    cfg.getEventAlgo("SGInputLoader").ExtraOutputs.add(
        ("AthRemoteExec::RequestDescriptor", f"StoreGateSvc+{REMOTE_EXEC_REQUEST_KEY}")
    )

    remote = ItkSplitTopCfg(flags, pipeline)
    cfg.merge(remote.build(flags))

    for key, value in remote.properties.items():
        kwargs.setdefault(key, value)
    kwargs.setdefault("SchedulerSvc", "AvalancheSchedulerSvc")
    cfg.addService(
        CompFactory.AthRemoteExec.RemoteExecHiveEventLoopMgr(
            "RemoteExecHiveEventLoopMgr", **kwargs
        )
    )

    # The server reads no bytestream of its own: the ByteStream codec installs
    # the events it decodes into the provider, where the pixel decoder reads them
    cfg.addService(CompFactory.ROBDataProviderSvc())
    return cfg


# ---------------------------------------------------------------------------
# Client
# ---------------------------------------------------------------------------


def _detectorCfg(flags) -> ComponentAccumulator:
    """ITk readout geometry, beam spot and field"""
    from BeamSpotConditions.BeamSpotConditionsConfig import BeamSpotCondAlgCfg
    from MagFieldServices.MagFieldServicesConfig import AtlasFieldCacheCondAlgCfg
    from PixelGeoModelXml.ITkPixelGeoModelConfig import ITkPixelReadoutGeometryCfg
    from StripGeoModelXml.ITkStripGeoModelConfig import ITkStripReadoutGeometryCfg

    acc = ComponentAccumulator()
    acc.merge(ITkPixelReadoutGeometryCfg(flags))
    acc.merge(ITkStripReadoutGeometryCfg(flags))
    acc.merge(BeamSpotCondAlgCfg(flags))
    acc.merge(AtlasFieldCacheCondAlgCfg(flags))
    return acc


def ItkSplitHostDetectorDescriptionSvcCfg(flags) -> ComponentAccumulator:
    """The traccc detector description in host memory only: the geometry ID
    map and the digitization the client's cell and measurement converters read.
    Configured directly, since the defaults of DeviceDetectorDescriptionSvcCfg
    are the device tools of the backend."""
    from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg

    acc = ComponentAccumulator()
    hostMR, hostCopy = _hostTools()
    acc.addService(
        CompFactory.ActsTrk.DeviceDetectorDescriptionSvc(
            "ActsDeviceDetectorDescriptionSvc",
            TrackingGeometrySvc=acc.getPrimaryAndMerge(ActsTrackingGeometrySvcCfg(flags)),
            MemoryResourcesTool=CompFactory.AthDevice.MemoryResourcesAdaptorTool(
                MainMRTool=hostMR, HostMRTool=hostMR
            ),
            CopyProviderTool=hostCopy,
            DeviceDigitizationObjectName="TracccDeviceDigitizationConfig",
            HostDigitizationObjectName="TracccHostDigitizationConfig",
            GeoIdMappingObjectName=GEO_ID_MAPPING,
            HostDetectorName="TracccHostDetectorGeometry",
            DeviceDetectorName="TracccDeviceDetectorGeometry",
        ),
        primary=True,
        create=True,
    )
    return acc


def ItkSplitClientInputsCfg(flags) -> ComponentAccumulator:
    """Pixel RDOs -> pixel bytestream for the ByteStream codec, and strip RDOs
    -> traccc strip cells in host memory for the TracccCells codec"""
    from ActsGPUEventCnv.ActsGPUEventCnvConfig import RDOtoTracccCellConverterAlgCfg
    from ByteStreamCnvSvc.ByteStreamConfig import ByteStreamToRawEventAlgCfg
    from ITkPixelByteStreamCnv.ITkPixelByteStreamCnvConfig import (
        ITkPixelEncodingAlgCfg,
    )
    from PixelReadoutGeometry.PixelReadoutGeometryConfig import (
        ITkPixelReadoutManagerCfg,
    )

    acc = ComponentAccumulator()

    acc.merge(ITkPixelReadoutManagerCfg(flags, name="ITkPixelReadoutManager"))
    rawCont = ("AthRemoteExec::RawEventCache", "StoreGateSvc+ITkPixelRawCont")
    acc.merge(ITkPixelEncodingAlgCfg(flags, ExtraOutputs={rawCont}))
    # The ByteStream codec picks the raw event up from the ROBDataProviderSvc
    acc.merge(
        ByteStreamToRawEventAlgCfg(
            flags,
            RawContainers=["ITkPixelRawCont"],
            ExtraInputs={rawCont},
            ExtraOutputs={
                ("AthRemoteExec::RawEventCache", f"StoreGateSvc+{BYTESTREAM_KEY}")
            },
        )
    )

    hostMR, hostCopy = _hostTools()
    acc.merge(
        RDOtoTracccCellConverterAlgCfg(
            flags,
            name="RemoteExecStripCellConverterAlg",
            ConvertPixelRDOs=False,
            TracccCells=STRIP_CELLS_KEY,
            HostMR=hostMR,
            DeviceMR=hostMR,
            CopiesTool=CompFactory.AthDevice.CopiesAdaptorTool(
                HostCopyTool=hostCopy, DeviceCopyTool=hostCopy
            ),
            # The server sorts the pixel and strip cells together
            CPUCellSorting=False,
        )
    )
    return acc


def _measurementsCfg(flags, pipeline: Pipeline) -> ComponentAccumulator:
    """traccc measurements -> xAOD clusters (+ pixel space points for g080)"""
    from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccMeasurementConverterAlgCfg

    acc = ComponentAccumulator()
    hostMR, hostCopy = _hostTools()
    acc.merge(
        TracccMeasurementConverterAlgCfg(
            flags,
            HostMR=hostMR,
            CopyProviderTool=hostCopy,
            InputMeasurements=MEASUREMENTS_KEY,
            ConvertClustersWithCells=False,
            GeoIdMapping=GEO_ID_MAPPING,
            OutputPixelClusters=PIXEL_CLUSTERS,
            # The host seeding of g080 needs the pixel space points
            OutputPixelSpacePoints=(
                PIXEL_SPACEPOINTS if pipeline is Pipeline.G080 else ""
            ),
            OutputMeasToPixelSP=MEAS_TO_PIXEL_SP,
            OutputMeasToStripCl=MEAS_TO_STRIP_CL,
            OutputStripClusters=STRIP_CLUSTERS,
        )
    )

    return acc


def ItkSplitClientTrackingCfg(flags, pipeline: Pipeline) -> ComponentAccumulator:
    """From what the server returned to the ACTS tracks of the primary pass.
    Primary pass only: no RoIs or PRD association for secondary passes."""
    extension = flags.Tracking.ActiveConfig.extension
    acc = ComponentAccumulator()

    acc.merge(ItkSplitHostDetectorDescriptionSvcCfg(flags))
    acc.merge(_measurementsCfg(flags, pipeline))

    if pipeline is Pipeline.G230:
        from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccTrackConverterAlgCfg

        hostMR, hostCopy = _hostTools()
        acc.merge(
            TracccTrackConverterAlgCfg(
                flags,
                HostMR=hostMR,
                CopyProviderTool=hostCopy,
                InputPixelClusters=PIXEL_CLUSTERS,
                InputStripClusters=STRIP_CLUSTERS,
                InputMeasToPixelSP=MEAS_TO_PIXEL_SP,
                InputMeasToStripCl=MEAS_TO_STRIP_CL,
                InputTracks=TRACKS_KEY,
                OutputTracks=f"{extension}Tracks",
            )
        )
        return acc

    from ActsConfig.ActsTrackFindingConfig import ActsTrackFindingCfg

    ckfKwargs = {}
    if pipeline is Pipeline.G080:
        from ActsConfig.ActsSeedingConfig import ActsSeedingCfg

        acc.merge(ActsSeedingCfg(flags))
    else:
        from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccTrkParamConverterAlgCfg

        acc.merge(
            TracccTrkParamConverterAlgCfg(
                flags,
                InputPackedTrkParams=PACKED_TRK_PARAMS_KEY,
                InputPixelClusters=PIXEL_CLUSTERS,
                InputStripClusters=STRIP_CLUSTERS,
                InputMeasToPixelSP=MEAS_TO_PIXEL_SP,
                InputMeasToStripCl=MEAS_TO_STRIP_CL,
                OutputTrackParameters=SEED_PARAMETERS,
                OutputSeedMeasurements=SEED_MEASUREMENTS,
            )
        )
        ckfKwargs = dict(
            SeedLabels=["PPP"],
            SeedContainerKeys=[],
            TrackParamsEstimationTool=[],
            InitialParametersKeys=[SEED_PARAMETERS],
            SeedMeasurementsKeys=[SEED_MEASUREMENTS],
        )

    acc.merge(ActsTrackFindingCfg(flags, **ckfKwargs))
    if flags.Acts.doAmbiguityResolution:
        from ActsConfig.ActsTrackFindingConfig import ActsAmbiguityResolutionCfg

        acc.merge(ActsAmbiguityResolutionCfg(flags))
    return acc


def ItkSplitTrackContainer(flags, pipeline: Pipeline) -> str:
    """The ACTS track container the TrackParticles are made from"""
    extension = flags.Tracking.ActiveConfig.extension
    # The device CKF of g230 is not followed by an ambiguity resolution
    if pipeline is not Pipeline.G230 and flags.Acts.doAmbiguityResolution:
        return f"{extension}ResolvedTracks"
    return f"{extension}Tracks"


def ItkSplitTrackParticlesCfg(flags, pipeline: Pipeline) -> ComponentAccumulator:
    """The xAOD TrackParticles of the primary pass"""
    from InDetConfig.ITkActsParticleCreationConfig import (
        ITkActsTrackParticleCreationCfg,
    )

    acc = ComponentAccumulator()
    acc.merge(
        ITkActsTrackParticleCreationCfg(
            flags,
            TrackContainers=[ItkSplitTrackContainer(flags, pipeline)],
            TrackParticleContainer=TRACK_PARTICLES,
            persistifyCollection=False,
        )
    )
    return acc


def ItkSplitClientCfg(
    flags, pipeline: Pipeline, target: str, **kwargs
) -> ComponentAccumulator:
    """The client job: RDOs in, xAOD TrackParticles out, with the GPU part of
    @c pipeline done by the server at @c target. @c kwargs go to the RequestAlg."""
    from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg

    cfg = MainServicesCfg(flags)
    cfg.merge(PoolReadCfg(flags))
    cfg.merge(_detectorCfg(flags))
    cfg.merge(ItkSplitClientInputsCfg(flags))

    fragment = ItkSplitTopCfg(flags, pipeline).onClient().fragment(fragmentName(pipeline))
    cfg.addEventAlgo(
        RequestAlg(
            f"RemoteExecItk{pipeline.name}Request",
            fragment,
            target=target,
            # The bytestream is picked up from the ROBDataProviderSvc, which
            # the codec declares no SG reads on: give the scheduler the edge
            ExtraInputs={
                ("AthRemoteExec::RawEventCache", f"StoreGateSvc+{BYTESTREAM_KEY}")
            },
            **kwargs,
        )
    )

    cfg.merge(ItkSplitClientTrackingCfg(flags, pipeline))
    cfg.merge(ItkSplitTrackParticlesCfg(flags, pipeline))
    return cfg


# ---------------------------------------------------------------------------
# Reference
# ---------------------------------------------------------------------------


def ItkSplitMonoCfg(flags, pipeline: Pipeline) -> ComponentAccumulator:
    """The same pipeline in one job, from the RDOs, with the upstream device
    chain: the reference for the split (it does not use the bytestream)."""
    from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
    from InDetConfig.ITkActsDeviceTrackRecoConfig import ITkActsDeviceTrackRecoCfg
    from InDetConfig.ITkActsParticleCreationConfig import (
        ITkActsTrackParticleCreationCfg,
    )

    cfg = MainServicesCfg(flags)
    cfg.merge(PoolReadCfg(flags))
    cfg.merge(_detectorCfg(flags))
    cfg.merge(ITkActsDeviceTrackRecoCfg(flags))
    cfg.merge(
        ITkActsTrackParticleCreationCfg(
            flags,
            TrackContainers=[ItkSplitTrackContainer(flags, pipeline)],
            TrackParticleContainer=TRACK_PARTICLES,
            persistifyCollection=False,
        )
    )
    return cfg
