#!/usr/bin/env athena

# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Run script for the full GPU clusterization chain:
#   RDO -> traccc cells -> traccc measurements -> xAOD clusters

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaCommon.Constants import DEBUG

from ActsGPUDataPreparation.ActsGPUDataPreparationConfig import DeviceClusterizationAlgCfg, DeviceSPFormationAlgCfg
from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import DeviceGBTSSeedingAlgCfg, DeviceTripletSeedingAlgCfg, DeviceTrkParamEstimationAlgCfg, DeviceTrackFindingAlgCfg
from ActsGPUEventCnv.ActsGPUEventCnvConfig import RDOtoTracccCellConverterAlgCfg, TracccMeasurementToXAODViaDeviceCfg
from ActsGPUGeometry.ActsGPUGeometryConfig import DeviceDetectorDescriptionCondAlgCfg
from ActsGPUMagField.ActsGPUMagFieldConfig import JSONDeviceMagFieldProviderSvcCfg

def GPUTrackingCfg(flags) -> ComponentAccumulator:
    acc = ComponentAccumulator()

    # Service runs first — loads all device detector description data into detStore
    acc.merge(DeviceDetectorDescriptionCondAlgCfg(flags))

    acc.merge(JSONDeviceMagFieldProviderSvcCfg(flags,
        DeviceMagFieldObjectName="TracccMagneticField",
        HostMagFieldObjectName="TracccHostMagField",
        OutputLevel = DEBUG
    ))
   
    acc.merge(RDOtoTracccCellConverterAlgCfg(flags,
        TracccCells = "TracccCellCollection",
        OutputLevel = DEBUG
    ))

    acc.merge(DeviceClusterizationAlgCfg(flags,
        InputTracccCells="TracccCellCollection",
        OutputTracccMeasurements="TracccMeasurementCollection",
        OutputTracccClusters="TracccClusterCollection",
        RetrieveClusterCells=flags.Tracking.doTruth,
        OutputLevel = DEBUG,
            
    ))

    acc.merge(DeviceSPFormationAlgCfg(flags,
        InputTracccMeasurements="TracccMeasurementCollection",
        OutputTracccPixelSpacepoints="TracccPixelSpacepointCollection",
        OutputLevel = DEBUG))

    acc.merge(DeviceGBTSSeedingAlgCfg(flags,
        InputTracccPixelSpacepoints="TracccPixelSpacepointCollection",
        InputTracccMeasurements="TracccMeasurementCollection",
        OutputTracccPixelSeeds="TracccPixelGBTSSeedCollection",
        OutputLevel = DEBUG))

    from AthenaConfiguration.ComponentFactory import CompFactory
    cpuTpe = CompFactory.ActsTrk.TrackParamsEstimationTool
    cpuCovariance = {name: cpuTpe.getDefaultProperty(name)
                     for name in ("sigmaLoc0", "sigmaLoc1", "sigmaPhi", "sigmaTheta",
                                  "sigmaQOverP", "sigmaT0", "initialSigmaPtRel")}
    acc.merge(DeviceTrkParamEstimationAlgCfg(flags,
        InputTracccSpacepoints="TracccPixelSpacepointCollection",
        InputTracccMeasurements="TracccMeasurementCollection",
        InputTracccSeeds="TracccPixelGBTSSeedCollection",
        InputTracccMagField="TracccMagneticField",
        OutputTracccTrackParameters="TracccTrkParamCollection",
        sigmaQOverPt=0.,  # the CPU tool has no q/pt term
        initialVarInflation=flags.Acts.initialVarInflation,
        **cpuCovariance,
    ))

    from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccMeasurementConverterAlgCfg
    acc.merge(TracccMeasurementConverterAlgCfg(flags,
        InputMeasurements="TracccMeasurementCollection",
        OutputPixelClusters="ITkPixelClusters",
        OutputStripClusters="ITkStripClusters",
        InputCells="TracccCellCollection",
        ConvertClustersWithCells = True,
        OutputLevel = DEBUG
    ))
        
    from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccTrkParamConversionCfg

    acc.merge(TracccTrkParamConversionCfg(flags,
        InputTrackParameters="TracccTrkParamCollection",
        InputSpacepoints="TracccPixelSpacepointCollection",
        InputSeeds="TracccPixelGBTSSeedCollection",
        PackedTrkParams="TracccPixelSeedCollectionPackedTrkParams",
        InputPixelClusters="ITkPixelClusters",
        InputStripClusters="ITkStripClusters",
        InputMeasToPixelSP="ITkTracccMeasToPixelSP",
        InputMeasToStripCl="ITkTracccMeasToStripCl",
        OutputTrackParameters="ITkTracccSeedParameters",
        OutputSeedMeasurements="ITkTracccSeedMeasurements",
        OutputLevel = DEBUG
    ))

    ckfKwargs = {}
    ckfKwargs = dict(
        SeedLabels=["PPP"],
        SeedContainerKeys=[],
        TrackParamsEstimationTool=[],
        InitialParametersKeys=["ITkTracccSeedParameters"],
        SeedMeasurementsKeys=["ITkTracccSeedMeasurements"])

    from ActsConfig.ActsTrackFindingConfig import ActsTrackFindingCfg
    acc.merge(ActsTrackFindingCfg(flags, **ckfKwargs))
    

    return acc

if __name__ == "__main__":
    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    from AthenaConfiguration.TestDefaults import defaultTestFiles

    flags = initConfigFlags()

    # ---- Input ----
    flags.Input.Files = defaultTestFiles.RDO_RUN4

    # Set the Main Pass (needed by ActsTrackFindingCfg via Tracking.ActiveConfig)
    flags = flags.cloneAndReplace(
        "Tracking.ActiveConfig",
        "Tracking.ITkActsPass")

    flags.Tracking.doPixelDigitalClustering = True
    # the build of detray geometry is required for the GPU chains
    flags.Acts.TrackingGeometry.BuildDetrayGeometry = True

    # Keep only the tracking geometry: the calo volumes cannot be
    # converted to a consistent Detray geometry
    from InDetConfig.ConfigurationHelpers import OnlyTrackingPreInclude
    OnlyTrackingPreInclude(flags)

    flags.Exec.MaxEvents = 1

    flags.fillFromArgs()

    flags.lock()

    from AthenaConfiguration.MainServicesConfig import MainServicesCfg
    acc = MainServicesCfg(flags)
    from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
    acc.merge(PoolReadCfg(flags))

    msg_svc = acc.getService('MessageSvc')
    msg_svc.Format = "%t % F%{:d}W%C%7W%R%T %0W%M".format(flags.Common.MsgSourceLength)

    # The track finding reads the beam spot: do not rely on the host seeding
    # to schedule it, since the seeds may come from elsewhere (e.g. the device)
    from BeamSpotConditions.BeamSpotConditionsConfig import BeamSpotCondAlgCfg
    acc.merge(BeamSpotCondAlgCfg(flags))

    # Needed for PixelID and SCT_ID
    from PixelGeoModelXml.ITkPixelGeoModelConfig import ITkPixelReadoutGeometryCfg
    acc.merge(ITkPixelReadoutGeometryCfg(flags))
    from StripGeoModelXml.ITkStripGeoModelConfig import ITkStripReadoutGeometryCfg
    acc.merge(ITkStripReadoutGeometryCfg(flags))

    acc.merge(GPUTrackingCfg(flags))
    acc.printConfig(withDetails=True, summariseProps=True)

    statusCode = acc.run(flags.Exec.MaxEvents)
    assert statusCode.isSuccess(), "Application execution did not succeed"