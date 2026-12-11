# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Python side of the codecs round-trip test utilities

This module is the registry of the AthRemoteExecCodecsGpu integration tests:
CodecsTopCfg accumulates one sequence per codec, and the generic client
runner picks a client configuration function from here by name (--client-cfg).
"""

from ActsGPUDataPreparation.ActsGPUDataPreparationConfig import (
    DeviceClusterizationAlgCfg,
    DeviceSPFormationAlgCfg,
)
from ActsGPUEventCnv.ActsGPUEventCnvConfig import (
    RDOtoTracccCellConverterAlgCfg,
)
from ActsGPUGeometry.ActsGPUGeometryConfig import DeviceDetectorDescriptionCondAlgCfg
from ActsGPUMagField.ActsGPUMagFieldConfig import JSONDeviceMagFieldProviderSvcCfg
from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import (
    DeviceGBTSSeedingAlgCfg,
    DeviceTrackFindingAlgCfg,
    DeviceTripletSeedingAlgCfg,
    DeviceTrkParamEstimationAlgCfg,
)
from AthDeviceComps.AthDeviceCompsConfig import CopyToolCfg, HostMemoryResourceToolCfg
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
from AthRemoteExecCodecs.Codecs import ByteStream
from AthRemoteExecCodecsGpu.Codecs import (
    TracccCells,
    TracccClusters,
    TracccTrackParameters,
    TracccTracks,
)
from AthRemoteExecCore.RemoteExecFragments import (
    REMOTE_EXEC_REQUEST_KEY,
    RemoteExecTop,
    RequestAlg,
)
from ByteStreamCnvSvc.ByteStreamConfig import ByteStreamToRawEventAlgCfg
from ITkPixelByteStreamCnv.ITkPixelByteStreamCnvConfig import (
    ITkPixelDecodingAlgCfg,
    ITkPixelEncodingAlgCfg,
)
from ITkStripsByteStreamCnv.ITkStripByteStreamCnvConfig import (
    ITkStripRawDataProviderCfg,
)
from PixelGeoModelXml.ITkPixelGeoModelConfig import ITkPixelReadoutGeometryCfg
from PixelReadoutGeometry.PixelReadoutGeometryConfig import ITkPixelReadoutManagerCfg
from StripGeoModelXml.ITkStripGeoModelConfig import ITkStripReadoutGeometryCfg


def test_TracccCfg(flags) -> ComponentAccumulator:
    """Mirror of GPUTrackingCfg() from ActsDeviceTrackReconstructionTest.py + some extras"""
    cfg = ComponentAccumulator()

    cfg.merge(ITkPixelReadoutGeometryCfg(flags))
    cfg.merge(ITkStripReadoutGeometryCfg(flags))
    cfg.merge(ITkPixelDecodingAlgCfg(flags))
    cfg.merge(ITkStripRawDataProviderCfg(flags))
    cfg.merge(DeviceDetectorDescriptionCondAlgCfg(flags))
    cfg.merge(
        JSONDeviceMagFieldProviderSvcCfg(
            flags,
            DeviceMagFieldObjectName="TracccMagneticField",
            HostMagFieldObjectName="TracccHostMagField",
        ),
    )

    # The bytestream is consumed through the ROBDataProviderSvc, which the
    # decoders declare no SG reads on: give the scheduler the explicit dependency
    for name in ("ITkPixelDecodingAlg", "ITkStripRawDataProvider"):
        cfg.getEventAlgo(name).ExtraInputs = {
            ("AthRemoteExec::RawEventCache", "StoreGateSvc+bytestream")
        }

    cfg.merge(
        RDOtoTracccCellConverterAlgCfg(
            flags,
            name="TracccCellsRdoConverter",
            ConvertStripRDOs=False,
            TracccCells="TracccCellCollection",
        )
    )
    cfg.merge(
        DeviceClusterizationAlgCfg(
            flags,
            InputTracccCells="TracccCellCollection",
            OutputTracccMeasurements="TracccMeasurementCollection",
            OutputTracccClusters="TracccClusterCollection",
            RetrieveClusterCells=True,
        )
    )
    cfg.merge(
        DeviceSPFormationAlgCfg(
            flags,
            InputTracccMeasurements="TracccMeasurementCollection",
            OutputTracccPixelSpacepoints="TracccPixelSpacepointCollection",
        )
    )

    cfg.merge(
        DeviceTripletSeedingAlgCfg(
            flags,
            InputTracccPixelSpacepoints="TracccPixelSpacepointCollection",
            OutputTracccPixelSeeds="TracccPixelTripletSeedCollection",
        )
    )

    cfg.merge(
        DeviceGBTSSeedingAlgCfg(
            flags,
            InputTracccPixelSpacepoints="TracccPixelSpacepointCollection",
            InputTracccMeasurements="TracccMeasurementCollection",
            OutputTracccPixelSeeds="TracccPixelGBTSSeedCollection",
        )
    )

    cfg.merge(
        DeviceTrkParamEstimationAlgCfg(
            flags,
            InputTracccSpacepoints="TracccPixelSpacepointCollection",
            InputTracccMeasurements="TracccMeasurementCollection",
            InputTracccSeeds="TracccPixelGBTSSeedCollection",
            OutputTracccTrackParameters="TracccTrkParamCollection",
            InputTracccMagField="TracccMagneticField",
        )
    )

    cfg.merge(
        DeviceTrackFindingAlgCfg(
            flags,
            InputTracccMeasurements="TracccMeasurementCollection",
            InputTracccMagField="TracccMagneticField",
            InputTracccTrackParameters="TracccTrkParamCollection",
            InputTracccDetectorGeometry="TracccDeviceDetectorGeometry",
            OutputTracccTracks="TracccTrackCollection",
        )
    )

    return cfg


def CodecsTopCfg(flags) -> RemoteExecTop:
    """Top level configuration. Attach all sequences that this package serves.

    Add one remote.add(...) block per codec.
    """
    remote = RemoteExecTop()

    payload = test_TracccCfg(flags)
    tools = {
        "encodeHostMR": payload.popToolsAndMerge(HostMemoryResourceToolCfg(flags)),
        "encodeCopyTool": payload.popToolsAndMerge(CopyToolCfg(flags)),
        "decodeHostMR": CompFactory.AthDevice.HostMemoryResourceTool(),
        "decodeCopyTool": CompFactory.AthDevice.HostCopyTool(),
    }

    # Instead of testing everything, we simply exercise each possible path that traccc EDM can take
    remote.add(
        "RemoteExecSeqTraccc",
        payload,
        outputs=[
            "TracccCellCollection",
            "TracccClusterCollection",  # IsJagged path
            "TracccTrackCollection",  # IsTrackContainer path
            "TracccTrkParamCollection",  # IsVector path
        ],
        boundaries={
            "bytestream": ByteStream(),
            "TracccCellCollection": TracccCells(**tools),
            "TracccClusterCollection": TracccClusters(**tools),
            "TracccTrackCollection": TracccTracks(**tools),
            "TracccTrkParamCollection": TracccTrackParameters(**tools),
        },
    )

    return remote


def CodecsLoopCfg(flags, **kwargs) -> ComponentAccumulator:
    """Configure the entire remote (server) job serving every sequence of this package"""

    if flags.Concurrency.NumThreads < 1:
        raise ValueError("CodecsLoopCfg needs Concurrency.NumThreads >= 1")

    cfg = MainServicesCfg(flags)
    cfg.setAppProperty(
        "EventLoop",
        "AthRemoteExec::RemoteExecHiveEventLoopMgr/RemoteExecHiveEventLoopMgr",
        overwrite=True,
    )

    cfg.getEventAlgo("SGInputLoader").ExtraOutputs.add(
        (
            "AthRemoteExec::RequestDescriptor",
            f"StoreGateSvc+{REMOTE_EXEC_REQUEST_KEY}",
        )
    )

    remote = CodecsTopCfg(flags)
    cfg.merge(remote.build(flags))

    for key, value in remote.properties.items():
        kwargs.setdefault(key, value)
    kwargs.setdefault("SchedulerSvc", "AvalancheSchedulerSvc")
    cfg.addService(
        CompFactory.AthRemoteExec.RemoteExecHiveEventLoopMgr(
            "RemoteExecHiveEventLoopMgr", **kwargs
        )
    )

    # The server reads no bytestream input of its own, but the codec installs
    # the events it decodes into the provider.
    cfg.addService(CompFactory.ROBDataProviderSvc())

    return cfg


def TracccClientCfg(flags, target, **kwargs) -> ComponentAccumulator:
    """Configure the traccc client job"""

    cfg = MainServicesCfg(flags)
    cfg.merge(PoolReadCfg(flags))

    # Encode the pixel RDOs read from the input into bytestream
    cfg.merge(ITkPixelReadoutManagerCfg(flags, name="ITkPixelReadoutManager"))
    cfg.merge(
        ITkPixelEncodingAlgCfg(
            flags,
            ExtraOutputs={
                ("AthRemoteExec::RawEventCache", "StoreGateSvc+ITkPixelRawCont")
            },
        )
    )

    # Assemble the encoded bytestream into a RawEvent and feed it to the
    # ROBDataProvider, where the bytestream codec picks it up
    cfg.merge(
        ByteStreamToRawEventAlgCfg(
            flags,
            RawContainers=["ITkPixelRawCont"],
            ExtraInputs={
                ("AthRemoteExec::RawEventCache", "StoreGateSvc+ITkPixelRawCont")
            },
            ExtraOutputs={("AthRemoteExec::RawEventCache", "StoreGateSvc+bytestream")},
        )
    )

    # Take the remote server configuration, declare that it's viewed by the
    # client and ask for the remote sequence
    fragment = CodecsTopCfg(flags).onClient().fragment("RemoteExecSeqTraccc")
    cfg.addEventAlgo(
        RequestAlg(
            "RemoteExecTracccRequest",
            fragment,
            target=target,
            # The bytestream is picked up from the ROBDataProviderSvc, which
            # the codec declares no SG reads on: give the scheduler the edge
            ExtraInputs={("AthRemoteExec::RawEventCache", "StoreGateSvc+bytestream")},
            **kwargs,
        )
    )

    # Verify the cells that came back
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_TracccCellSizeAlg(
            "RemoteExecTracccCellsVerify",
            Collection="TracccCellCollection",
        )
    )

    # Verify the clusters that came back
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_TracccClusterSizeAlg(
            "RemoteExecTracccClustersVerify",
            Collection="TracccClusterCollection",
        )
    )

    # Verify the tracks that came back
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_TracccTrackContainerSizeAlg(
            "RemoteExecTracccTracksVerify",
            Collection="TracccTrackCollection",
        )
    )

    # Verify the tracks that came back
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_TracccTrackParametersSizeAlg(
            "RemoteExecTracccTracksParametersVerify",
            Collection="TracccTrkParamCollection",
        )
    )

    return cfg
