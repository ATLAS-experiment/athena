# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthDeviceComps.AthDeviceCompsConfig import (
    HostMemoryResourceToolCfg,
    DeviceMemoryResourceToolCfg,
    MemoryResourcesToolCfg,
    CopyToolCfg,
    CopiesToolCfg,
)
from AthenaConfiguration.Enums import BeamType
from StripGeoModelXml.ITkStripGeoModelConfig import ITkStripReadoutGeometryCfg
from AthCUDAServices.AthCUDAServicesConfig import StreamToolCfg
from ActsGPUGeometry.ActsGPUGeometryConfig import DeviceDetectorDescriptionSvcCfg
from AthenaCommon.Constants import INFO

# ============================================================
# Algorithm configurations
# ============================================================

def RDOtoTracccCellConverterAlgCfg(flags,
                                   name="RDOtoTracccCellConverterAlg",
                                   **kwargs) -> ComponentAccumulator:
    #TODO: remove this once MC is fixed
    if not flags.Tracking.doPixelDigitalClustering:
        raise ValueError("clusterization on device is not compatible "
            "with analog clustering at the moment due to incorrent "
            "ToT values for Pixel hits in the simulation data.")

    if flags.ITk.selectStripIntimeHits and 'timeBins' not in kwargs:
        coll_25ns = flags.Beam.BunchSpacing<=25 and flags.Beam.Type is BeamType.Collisions
        kwargs.setdefault("timeBins", "01X" if coll_25ns else "X1X")

    acc = ComponentAccumulator()
    kwargs.setdefault("HostMR", acc.popToolsAndMerge(HostMemoryResourceToolCfg(flags)))
    kwargs.setdefault("DeviceMR", acc.popToolsAndMerge(DeviceMemoryResourceToolCfg(flags)))
    kwargs.setdefault("CopiesTool", acc.popToolsAndMerge(CopiesToolCfg(flags)))
    kwargs.setdefault("PixelRDO",    "ITkPixelRDOs")
    kwargs.setdefault("StripRDO",    "ITkStripRDOs")
    kwargs.setdefault("TracccCells", "TracccCells")
    kwargs.setdefault("HostDigitizationObjectName", "TracccHostDigitizationConfig")
    kwargs.setdefault("GeoIdMappingObjectName",     "TracccGeometryIdMapping")
    kwargs.setdefault("CPUCellSorting", not flags.Acts.Device.doCellSorting)
    kwargs.setdefault("UsePixelToTForCellActivation", not flags.Tracking.doPixelDigitalClustering)

     # Configure RegSelTools if using ROI-seeded processing
    if kwargs.get("RoIs"):
        from RegionSelector.RegSelToolConfig import regSelTool_ITkPixel_Cfg, regSelTool_ITkStrip_Cfg
        kwargs.setdefault('RegSelToolPixel', acc.popToolsAndMerge(regSelTool_ITkPixel_Cfg(flags)))
        kwargs.setdefault('RegSelToolSCT', acc.popToolsAndMerge(regSelTool_ITkStrip_Cfg(flags)))


    acc.addEventAlgo(
        CompFactory.ActsTrk.RDOtoTracccCellConverterAlg(name, **kwargs))
    return acc

def PhaseIIRDOtoTracccCellConverterAlgCfg(flags,
                                   name="PhaseIIRDOtoTracccCellConverterAlg",
                                   **kwargs) -> ComponentAccumulator:
    #TODO: remove this once MC is fixed
    if not flags.Tracking.doPixelDigitalClustering:
        raise ValueError("clusterization on device is not compatible "
            "with analog clustering at the moment due to incorrent "
            "ToT values for Pixel hits in the simulation data.")

    if flags.ITk.selectStripIntimeHits and 'timeBins' not in kwargs:
        coll_25ns = flags.Beam.BunchSpacing<=25 and flags.Beam.Type is BeamType.Collisions
        kwargs.setdefault("timeBins", "01X" if coll_25ns else "X1X")

    acc = ComponentAccumulator()
    kwargs.setdefault("HostMR", acc.popToolsAndMerge(HostMemoryResourceToolCfg(flags)))
    kwargs.setdefault("DeviceMR", acc.popToolsAndMerge(DeviceMemoryResourceToolCfg(flags)))
    kwargs.setdefault("CopiesTool", acc.popToolsAndMerge(CopiesToolCfg(flags)))
    kwargs.setdefault("PixelRDO", "ITkPixelRDOs")
    kwargs.setdefault("StripRDO", "ITkStripRDOs")
    kwargs.setdefault("TracccCells", "TracccCellsFromPh2RDO")
    kwargs.setdefault("HostDigitizationObjectName", "TracccHostDigitizationConfig")
    kwargs.setdefault("GeoIdMappingObjectName",     "TracccGeometryIdMapping")
    kwargs.setdefault("CPUCellSorting", not flags.Acts.Device.doCellSorting)
    kwargs.setdefault("UsePixelToTForCellActivation", not flags.Tracking.doPixelDigitalClustering)
    acc.addEventAlgo(
        CompFactory.ActsTrk.PhaseIIRDOtoTracccCellConverterAlg(name, **kwargs))
    return acc

def TracccCellValidationAlgCfg(flags,
        name="TracccCellValidationAlg",
        **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    kwargs.setdefault("HostMR", acc.popToolsAndMerge(HostMemoryResourceToolCfg(flags)))
    kwargs.setdefault("DeviceCopyTool", acc.popToolsAndMerge(CopyToolCfg(flags)))
    kwargs.setdefault("ReferenceCells", "TracccCellsLegacy")
    kwargs.setdefault("Cells",          "TracccCells")
    acc.addEventAlgo(
        CompFactory.ActsTrk.TracccCellValidationAlg(name, **kwargs))
    return acc

def TracccMeasurementConverterAlgCfg(flags,
                                     name="TracccMeasurementConverterAlg",
                                     **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    kwargs.setdefault("HostMR", acc.popToolsAndMerge(HostMemoryResourceToolCfg(flags)))
    kwargs.setdefault("CopyProviderTool", acc.popToolsAndMerge(CopyToolCfg(flags)))
    kwargs.setdefault("InputMeasurements", "TracccMeasurements")
    kwargs.setdefault("InputClusters", "TracccClusterCollection")
    kwargs.setdefault("InputCells", "TracccCells")
    kwargs.setdefault("OutputPixelClusters", "ITkTracccPixelClusters")
    kwargs.setdefault("OutputStripClusters", "ITkTracccStripClusters")
    kwargs.setdefault("ConvertClustersWithCells", False)
    acc.addEventAlgo(
        CompFactory.ActsTrk.TracccMeasurementConverterAlg(name, **kwargs))
    return acc

def TracccSeedConverterAlgCfg(flags,
                                     name="TracccSeedConverterAlg",
                                     **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    kwargs.setdefault("HostMR", acc.popToolsAndMerge(HostMemoryResourceToolCfg(flags)))
    kwargs.setdefault("CopyProviderTool", acc.popToolsAndMerge(CopyToolCfg(flags)))
    kwargs.setdefault("InputSpacepoints", "TracccMeasurements")
    kwargs.setdefault("InputSeeds", "TracccClusterCollection")
    kwargs.setdefault("OutputSeeds", "ITkTracccSeeds")
    acc.addEventAlgo(
        CompFactory.ActsTrk.TracccSeedConverterAlg(name, **kwargs))
    return acc   

def TracccTrkParamConverterAlgCfg(flags,
                                        name="TracccTrkParamConverterAlg",
                                        **kwargs) -> ComponentAccumulator:
    """Converts the packed track parameters, copied to the host by
    TracccTrkParamDeviceConverterAlg, into the host containers the CKF reads.
    Only deals with host objects: no device tools needed."""
    acc = ComponentAccumulator()
    kwargs.setdefault("InputPackedTrkParams", "TracccPixelSeedsPackedTrkParams")
    kwargs.setdefault("InputPixelClusters", "ITkTracccPixelClusters")
    kwargs.setdefault("InputStripClusters", "ITkTracccStripClusters")
    kwargs.setdefault("InputMeasToPixelSP", "ITkTracccMeasToPixelSP")
    kwargs.setdefault("InputMeasToStripCl", "ITkTracccMeasToStripCl")
    kwargs.setdefault("OutputTrackParameters", "ITkTracccSeedParameters")
    kwargs.setdefault("OutputSeedMeasurements", "ITkTracccSeedMeasurements")
    from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg
    kwargs.setdefault("TrackingGeometrySvc", acc.getPrimaryAndMerge(ActsTrackingGeometrySvcCfg(flags)))
    acc.addEventAlgo(
        CompFactory.ActsTrk.TracccTrkParamConverterAlg(name, **kwargs))
    return acc

def TracccTrackConverterAlgCfg(flags,
                                     name="TracccTrackConverterAlg",
                                     **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    kwargs.setdefault("HostMR", acc.popToolsAndMerge(HostMemoryResourceToolCfg(flags)))
    kwargs.setdefault("CopyProviderTool", acc.popToolsAndMerge(CopyToolCfg(flags)))
    kwargs.setdefault("InputTracks", "TracccMeasurements")
    kwargs.setdefault("OutputTracks", "ITkTracccTracks")
    kwargs.setdefault("HostDetectorName", "TracccHostDetectorGeometry")
    acc.addEventAlgo(
        CompFactory.ActsTrk.TracccTrackConverterAlg(name, **kwargs))
    return acc 

def xAODToTracccMeasurementConverterAlgCfg(flags,
                                           name="xAODToTracccMeasurementConverterAlg",
                                           **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    kwargs.setdefault("MemoryResourcesTool", acc.popToolsAndMerge(MemoryResourcesToolCfg(flags)))
    kwargs.setdefault("CopiesTool", acc.popToolsAndMerge(CopiesToolCfg(flags)))
    kwargs.setdefault("InputPixelClusters", "ITkPixelClusters")
    kwargs.setdefault("InputStripClusters", "ITkStripClusters")
    kwargs.setdefault("OutputTracccMeasurements", "TracccMeasurementCollection")
    kwargs.setdefault("OutputMeasToPixelCluster", "TracccMeasToPixelCluster")
    kwargs.setdefault("OutputMeasToStripCluster", "TracccMeasToStripCluster")
    kwargs.setdefault("GeoIdMappingObjectName", "TracccGeometryIdMapping")
    kwargs.setdefault("HostConditionsObjectName", "TracccHostCondConfig")
    kwargs.setdefault("HostDigitizationObjectName", "TracccHostDigitizationConfig")
    acc.addEventAlgo(
        CompFactory.ActsTrk.xAODToTracccMeasurementConverterAlg(name, **kwargs))
    return acc

def xAODToTracccSpacePointConverterAlgCfg(flags,
                                          name="xAODToTracccSpacePointConverterAlg",
                                          **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    kwargs.setdefault("MemoryResourcesTool", acc.popToolsAndMerge(MemoryResourcesToolCfg(flags)))
    kwargs.setdefault("CopiesTool", acc.popToolsAndMerge(CopiesToolCfg(flags)))
    kwargs.setdefault("InputSpacePoints", ["ITkPixelSpacePoints"])
    kwargs.setdefault("InputMeasToCluster", "TracccMeasToPixelCluster")
    kwargs.setdefault("OutputTracccSpacepoints", "TracccPixelSpacepointCollection")
    kwargs.setdefault("OutputSPToHostContainer", f"{kwargs['OutputTracccSpacepoints']}ToHostContainer")
    kwargs.setdefault("OutputSPToHostIndex", f"{kwargs['OutputTracccSpacepoints']}ToHostIndex")
    # Only strip space points carry the geometry the calibrations are built from
    if any("Strip" in key for key in kwargs["InputSpacePoints"]):
        kwargs.setdefault("OutputStripCalibrations",
                          f"{kwargs['OutputTracccSpacepoints']}StripCalibrations")
    # the converter chooses the space point variances for the traccc seeding
    from ActsConfig.ActsSeedingConfig import ActsSeedingGeometryCfg, setPixelSpacePointVarianceDefaults
    setPixelSpacePointVarianceDefaults(flags, kwargs)
    acc.merge(ActsSeedingGeometryCfg(flags))
    acc.addEventAlgo(
        CompFactory.ActsTrk.xAODToTracccSpacePointConverterAlg(name, **kwargs))
    return acc    

def TracccSeedDeviceConverterAlgCfg(flags,
                                      name="TracccSeedDeviceConverterAlg",
                                      **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    # Pinned host memory for the bulk copy
    kwargs.setdefault("HostMR", acc.popToolsAndMerge(HostMemoryResourceToolCfg(flags)))
    # Tools for the device step (same as TracccMeasurementDeviceConverterAlg)
    kwargs.setdefault("MemoryResourcesTool", acc.popToolsAndMerge(MemoryResourcesToolCfg(flags)))
    kwargs.setdefault("CopiesProviderTool", acc.popToolsAndMerge(CopiesToolCfg(flags)))
    kwargs.setdefault("StreamTool", acc.popToolsAndMerge(StreamToolCfg(flags)))
    # Own output key, so it can run side by side with TracccSeedConverterAlg
    kwargs.setdefault("OutputSeeds", "ITkTracccSeedsFromDevice")
    # Map of traccc msmt to pixel index (two options on how to get it on device)
    kwargs.setdefault("InputMeasurements", "TracccMeasurements")
    kwargs.setdefault("InputMeasToPixelIndex", "")   # empty: map built in this alg
    acc.addEventAlgo(
        CompFactory.ActsTrk.TracccSeedDeviceConverterAlg(name, **kwargs))
    return acc

def TracccTrkParamDeviceConverterAlgCfg(flags,
        name="TracccTrkParamDeviceConverterAlg",
        **kwargs) -> ComponentAccumulator:
    """Packs, on device, the track parameters and the measurement indices of
    each traccc seed into one buffer, and copies it to the host for
    TracccTrkParamConverterAlg."""
    acc = ComponentAccumulator()
    kwargs.setdefault("InputTrackParameters", "TracccTrkParam")
    kwargs.setdefault("InputSpacepoints", "TracccPixelSpacepointCollection")
    kwargs.setdefault("InputSeeds", "TracccPixelSeeds")
    kwargs.setdefault("OutputPackedTrkParams", f"{kwargs['InputSeeds']}PackedTrkParams")
    kwargs.setdefault("CopiesProviderTool", acc.popToolsAndMerge(CopiesToolCfg(flags)))
    kwargs.setdefault("MemoryResourcesTool", acc.popToolsAndMerge(MemoryResourcesToolCfg(flags)))
    kwargs.setdefault("StreamTool", acc.popToolsAndMerge(StreamToolCfg(flags)))
    acc.addEventAlgo(
        CompFactory.ActsTrk.TracccTrkParamDeviceConverterAlg(name, **kwargs))
    return acc

def TracccMeasurementDeviceConverterAlgCfg(flags,
        name="TracccMeasurementDeviceConverterAlg",
        **kwargs) -> ComponentAccumulator:
    """Converts traccc measurements on the device into
    Device{Pixel,Strip}MeasurementContainer, copied to host memory.
    Produces no xAOD: see DeviceMeasurementToXAODConverterAlgCfg."""
    acc = ComponentAccumulator()
    kwargs.setdefault("InputMeasurements", "TracccMeasurements")
    kwargs.setdefault("OutputDevicePixelMeasurements", "ITkDevicePixelMeasurements")
    kwargs.setdefault("OutputDeviceStripMeasurements", "ITkDeviceStripMeasurements")
    kwargs.setdefault("CopiesProviderTool", acc.popToolsAndMerge(CopiesToolCfg(flags)))
    kwargs.setdefault("MemoryResourcesTool", acc.popToolsAndMerge(MemoryResourcesToolCfg(flags)))
    kwargs.setdefault("StreamTool", acc.popToolsAndMerge(StreamToolCfg(flags)))
    kwargs.setdefault("DeviceConditionsObjectName", "TracccDeviceCondConfig")
    kwargs.setdefault("DeviceDetectorName", "TracccDeviceDetectorGeometry")
    acc.addEventAlgo(
        CompFactory.ActsTrk.TracccMeasurementDeviceConverterAlg(name, **kwargs))
    return acc

def DeviceMeasurementToXAODConverterAlgCfg(flags,
        name="DeviceMeasurementToXAODConverterAlg",
        **kwargs) -> ComponentAccumulator:
    """Makes xAOD clusters (and optionally the traccc index -> cluster index
    maps) from measurements converted on the device, in host memory.
    Host only: configures no device component."""
    if flags.Tracking.doTruth:
        raise ValueError("Clusters converted on the device carry no RDO "
            "association and are not compatible with flags.Tracking.doTruth.")
    acc = ComponentAccumulator()
    kwargs.setdefault("InputPixelMeasurements", "ITkDevicePixelMeasurements")
    kwargs.setdefault("InputStripMeasurements", "ITkDeviceStripMeasurements")
    kwargs.setdefault("OutputPixelClusters", "ITkTracccPixelClusters")
    kwargs.setdefault("OutputStripClusters", "ITkTracccStripClusters")
    acc.addEventAlgo(
        CompFactory.ActsTrk.DeviceMeasurementToXAODConverterAlg(name, **kwargs))
    return acc

def TracccMeasurementToXAODViaDeviceCfg(flags,
        InputMeasurements="TracccMeasurements",
        OutputPixelClusters="ITkTracccPixelClusters",
        OutputStripClusters="ITkTracccStripClusters",
        OutputMeasToPixelIndex="",
        OutputMeasToPixelSP="",
        OutputMeasToStripCl="",
        OutputLevel=INFO,
        nameSuffix="") -> ComponentAccumulator:
    """Both halves in one job: traccc measurements -> xAOD clusters."""
    pixels = f"{OutputPixelClusters}DeviceMeasurements"
    strips = f"{OutputStripClusters}DeviceMeasurements"
    acc = ComponentAccumulator()
    
    acc.merge(TracccMeasurementDeviceConverterAlgCfg(flags,
        name=f"TracccMeasurementDeviceConverterAlg{nameSuffix}",
        InputMeasurements=InputMeasurements,
        OutputDevicePixelMeasurements=pixels,
        OutputDeviceStripMeasurements=strips,
        OutputMeasToPixelIndex=OutputMeasToPixelIndex,
        OutputLevel=OutputLevel))
    
    acc.merge(DeviceMeasurementToXAODConverterAlgCfg(flags,
        name=f"DeviceMeasurementToXAODConverterAlg{nameSuffix}",
        InputPixelMeasurements=pixels,
        InputStripMeasurements=strips,
        OutputPixelClusters=OutputPixelClusters,
        OutputStripClusters=OutputStripClusters,
        OutputMeasToPixelSP=OutputMeasToPixelSP,
        OutputMeasToStripCl=OutputMeasToStripCl,
        OutputLevel=OutputLevel))
        
    return acc

def TracccTrkParamConversionCfg(flags,
        name="TracccTrkParam",
        PackedTrkParams=None,
        **kwargs) -> ComponentAccumulator:
    """Full conversion of the device track parameters of the traccc seeds to
    the host containers the CKF reads (for local jobs):
    TracccTrkParamDeviceConverterAlg (packs on device, copies to host) followed
    by TracccTrkParamConverterAlg (host only)."""
    deviceProps = ("InputTrackParameters", "InputSpacepoints", "InputSeeds",
                   "CopiesProviderTool", "MemoryResourcesTool", "StreamTool")
    deviceKwargs = {key: kwargs.pop(key) for key in deviceProps if key in kwargs}
    if "OutputLevel" in kwargs:
        deviceKwargs["OutputLevel"] = kwargs["OutputLevel"]
    if PackedTrkParams is not None:
        deviceKwargs["OutputPackedTrkParams"] = PackedTrkParams

    acc = ComponentAccumulator()
    acc.merge(TracccTrkParamDeviceConverterAlgCfg(flags,
        name=f"{name}DeviceConverterAlg", **deviceKwargs))
    # The device converter config derives the default intermediate key
    packedKey = acc.getEventAlgo(f"{name}DeviceConverterAlg").OutputPackedTrkParams
    kwargs["InputPackedTrkParams"] = packedKey
    acc.merge(TracccTrkParamConverterAlgCfg(flags,
        name=f"{name}ConverterAlg", **kwargs))
    return acc

def ClusterValidationAlgCfg(flags,
        name="ClusterValidationAlgCfg",
        **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    acc.addEventAlgo(
        CompFactory.ActsTrk.ClusterValidationAlg(name, **kwargs))
    return acc

def SeedValidationAlgCfg(flags,
    name="SeedValidationAlg",
    **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    acc.addEventAlgo(
        CompFactory.ActsTrk.SeedValidationAlg(name, **kwargs))
    return acc

def TracccCellsToPhaseIIRDOConverterAlgCfg(flags,
        name="TracccCellsToPhaseIIRDOConverterAlgCfg",
        **kwargs)-> ComponentAccumulator:
    acc = ComponentAccumulator()

    kwargs.setdefault("TracccCells", "TracccCells")
    kwargs.setdefault("PixelRDOs", "ITkPixelRDOs")
    kwargs.setdefault("StripRDOs", "ITkStripRDOs")
    kwargs.setdefault("HostMR", acc.popToolsAndMerge(HostMemoryResourceToolCfg(flags)))
    kwargs.setdefault("CopiesTool", acc.popToolsAndMerge(CopiesToolCfg(flags)))
    kwargs.setdefault("DeviceDetectorDescriptionSvc", acc.getPrimaryAndMerge(DeviceDetectorDescriptionSvcCfg(flags)))
    acc.addEventAlgo(
        CompFactory.ActsTrk.TracccCellsToPhaseIIRDOConverterAlg(name, **kwargs))

    return acc


def TracccStripSpacepointConverterAlgCfg(
        flags, name="TracccStripSpacepointConverterAlg", **kwargs):
    """Convert standard/overlap GPU SPs to separate transient xAOD containers."""
    acc = ComponentAccumulator()
    acc.merge(ITkStripReadoutGeometryCfg(flags))
    kwargs.setdefault("HostMR", acc.popToolsAndMerge(HostMemoryResourceToolCfg(flags)))
    kwargs.setdefault("CopyProviderTool", acc.popToolsAndMerge(CopyToolCfg(flags)))
    acc.addEventAlgo(CompFactory.ActsTrk.TracccStripSpacepointConverterAlg(name, **kwargs))
    return acc


def TracccPixelSpacepointConverterAlgCfg(
        flags, name="TracccPixelSpacepointConverterAlg", **kwargs):
    """Convert GPU Pixel SPs to xAOD and associate their input clusters."""
    acc = ComponentAccumulator()
    kwargs.setdefault("HostMR", acc.popToolsAndMerge(HostMemoryResourceToolCfg(flags)))
    kwargs.setdefault("CopyProviderTool", acc.popToolsAndMerge(CopyToolCfg(flags)))
    acc.addEventAlgo(CompFactory.ActsTrk.TracccPixelSpacepointConverterAlg(name, **kwargs))
    return acc
