# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.Enums import FlagEnum

from ActsGPUGeometry.ActsGPUGeometryConfig import DeviceDetectorDescriptionCondAlgCfg
from ActsConfig.ActsConfigFlags import DeviceTritonMode, HostCKFInput
from ActsGPUDataPreparation.ActsGPUDataPreparationConfig import DeviceClusterizationAlgCfg

class DataLocation(FlagEnum):
    HOST   = "host"    # Athena objects on CPU
    DEVICE = "device"  # Traccc buffers on GPU

def ITkActsDeviceTrackRecoCfg(flags, *, previousExtension=None):
    acc = ComponentAccumulator()

    tritonMode = flags.Acts.Device.tritonMode
    if flags.Acts.Device.doStripSpacePointFormation:
        if not flags.Acts.Device.doClusterization:
            raise ValueError("GPU Strip SP formation requires device clustering "
                             "(flags.Acts.Device.doClusterization=True)")
        if tritonMode is not DeviceTritonMode.Off:
            raise ValueError("GPU Strip SP pipeline configuration requires "
                             "Acts.Device.tritonMode=DeviceTritonMode.Off")
    doDeviceSteps = (flags.Acts.Device.doClusterization,
                     flags.Acts.Device.doSeeding,
                     flags.Acts.Device.doTrackReconstruction)
    if tritonMode is DeviceTritonMode.Server and not all(doDeviceSteps):
        raise ValueError("Acts.Device.tritonMode=Server runs the full chain on "
            "the device: Acts.Device.doClusterization, doSeeding and "
            "doTrackReconstruction must all be True.")
    if tritonMode is DeviceTritonMode.Client and any(doDeviceSteps):
        raise ValueError("Acts.Device.tritonMode=Client sends the event to the "
            "Triton server instead of running on the device: "
            "Acts.Device.doClusterization, doSeeding and doTrackReconstruction "
            "must all be False.")

    # Bring up shared device infrastructure once, upfront
    print(f"Setting up GPU algorithms with {flags.Device.Backend.value} backend")

    acc.merge(DeviceDetectorDescriptionCondAlgCfg(flags))

    if tritonMode is DeviceTritonMode.Client:
        from TracccTritonClient.TracccTritonClientConfig import TritonTracccTrackMakerCfg
        acc.merge(TritonTracccTrackMakerCfg(flags))
        acc.merge(ITkActsDeviceTrackRecoPostProcessingCfg(flags, previousExtension=previousExtension))
        return acc

    # --- Clusterization ---
    if flags.Acts.Device.doClusterization and tritonMode is DeviceTritonMode.Server:
        # The cells are recorded by the Triton backend from the client request
        acc.merge(DeviceClusterizationAlgCfg(flags,
            InputTracccCells="TracccCellCollection",
            OutputTracccMeasurements="TracccMeasurementCollection",
            OutputTracccClusters="TracccClusterCollection",
            RetrieveClusterCells=True))
        clustersLocation = DataLocation.DEVICE

    elif flags.Acts.Device.doClusterization:

        #TODO: remove this once MC is fixed
        if not flags.Tracking.doPixelDigitalClustering:
            raise ValueError("clusterization on device is not compatible "
                "with analog clustering at the moment due to incorrent "
                "ToT values for Pixel hits in the simulation data.")

        # Create RoI for secondary passes (e.g. LargeD0) to reuse
        from ActsConfig.ActsRegionsOfInterestConfig import ActsRegionsOfInterestCreatorAlgCfg
        acc.merge(ActsRegionsOfInterestCreatorAlgCfg(flags,
            name=f"{flags.Tracking.ActiveConfig.extension}RegionsOfInterestCreatorAlg"))

        # PLR has no device clustering; run it on the host as a sidecar
        if flags.Detector.EnablePLR:
            from ActsConfig.ActsClusterizationConfig import ActsPLRClusterizationAlgCfg
            acc.merge(ActsPLRClusterizationAlgCfg(
                flags,
                name=f"{flags.Tracking.ActiveConfig.extension}PLRClusterizationAlg",
                RoIs=f"{flags.Tracking.ActiveConfig.extension}RegionOfInterest"))

        print("Performing clusterization on device")

        # setup RDO converter
        if flags.Acts.EDM.PhaseII :
            from ActsConfig.ActsPhaseIIRawDataEdmConfig import (
                PhaseIIPixelRawDataContainerCfg,
                PhaseIIStripRawDataContainerCfg,
            )
            acc.merge(PhaseIIPixelRawDataContainerCfg(flags))
            acc.merge(PhaseIIStripRawDataContainerCfg(flags))
            from ActsGPUEventCnv.ActsGPUEventCnvConfig import PhaseIIRDOtoTracccCellConverterAlgCfg
            acc.merge(PhaseIIRDOtoTracccCellConverterAlgCfg(flags,
                TracccCells = "TracccCellCollection",
                ))
        else:
            from ActsGPUEventCnv.ActsGPUEventCnvConfig import RDOtoTracccCellConverterAlgCfg
            acc.merge(RDOtoTracccCellConverterAlgCfg(flags,
                TracccCells = "TracccCellCollection",
                ))

        # setup traccc clusterization
        acc.merge(DeviceClusterizationAlgCfg(flags,
            InputTracccCells="TracccCellCollection",
            OutputTracccMeasurements="TracccMeasurementCollection",
            OutputTracccClusters="TracccClusterCollection",
            RetrieveClusterCells=flags.Tracking.doTruth,
            previousExtension=previousExtension))
        clustersLocation = DataLocation.DEVICE

    else:
        from InDetConfig.ITkActsDataPreparationConfig import ITkActsDataPreparationCfg
        acc.merge(ITkActsDataPreparationCfg(flags, previousExtension=previousExtension))
        clustersLocation = DataLocation.HOST

    if flags.Acts.Device.doStripSpacePointFormation:
        from ActsGPUDataPreparation.ActsGPUDataPreparationConfig import DeviceStripSPFormationAlgCfg
        acc.merge(DeviceStripSPFormationAlgCfg(flags,
            InputTracccMeasurements="TracccMeasurementCollection",
            OutputTracccStripSpacepoints="TracccStripSpacepointCollection",
            OutputTracccStripOverlapSpacepoints="TracccStripOverlapSpacepointCollection"))

    # --- Seeding ---
    if flags.Acts.Device.doSeeding:

        if clustersLocation is not DataLocation.DEVICE:
            raise ValueError("Device seeding requires device clusterization "
                "(flags.Acts.Device.doClusterization=True): it reads the "
                "traccc measurement collection straight out of device memory "
                "and there is currently no host->device measurement converter.")
 
        # Pixel space point formation on device
        from ActsGPUDataPreparation.ActsGPUDataPreparationConfig import DeviceSPFormationAlgCfg
        acc.merge(DeviceSPFormationAlgCfg(flags,
            name="DeviceSPFormationAlg",
            InputTracccMeasurements="TracccMeasurementCollection",
            OutputTracccPixelSpacepoints="TracccPixelSpacepointCollection"))

        from ActsConfig.ActsConfigFlags import SeedingStrategy

        print(f"Performing seeding on device with seeding strategy set to {flags.Acts.Device.seedingStrategy}")
        if flags.Acts.Device.seedingStrategy is SeedingStrategy.Gbts:
            from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import DeviceGBTSSeedingAlgCfg
            acc.merge(DeviceGBTSSeedingAlgCfg(flags,
                name="DeviceGBTSSeedingAlg",
                InputTracccPixelSpacepoints="TracccPixelSpacepointCollection",
                InputTracccMeasurements="TracccMeasurementCollection",
                OutputTracccPixelSeeds="TracccPixelSeedCollection"))
        else:
            from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import DeviceTripletSeedingAlgCfg
            acc.merge(DeviceTripletSeedingAlgCfg(flags,
                name="DeviceTripletSeedingAlg",
                InputTracccPixelSpacepoints="TracccPixelSpacepointCollection",
                OutputTracccPixelSeeds="TracccPixelSeedCollection"))

        seedsLocation = DataLocation.DEVICE

    else:

        # If clusterization was on device, need to copy them to host first
        # and schedule space point formation
        if clustersLocation is DataLocation.DEVICE:
            from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccMeasurementConverterAlgCfg
            acc.merge(TracccMeasurementConverterAlgCfg(flags,
                InputMeasurements="TracccMeasurementCollection",
                InputClusters="TracccClusterCollection",
                InputCells="TracccCellCollection",
                ConvertClustersWithCells = flags.Tracking.doTruth,
                OutputPixelSpacePoints="ITkPixelSpacePoints",
                OutputPixelClusters="ITkPixelClusters",
                OutputStripClusters="ITkStripClusters"
            ))

            if flags.Acts.Device.doStripSpacePointFormation:
                from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccStripSpacepointConverterAlgCfg
                acc.merge(TracccStripSpacepointConverterAlgCfg(flags,
                    InputStripSpacepoints="TracccStripSpacepointCollection",
                    InputStripOverlapSpacepoints="TracccStripOverlapSpacepointCollection",
                    StripClusters="ITkStripClusters",
                    InputMeasToStripCl="ITkTracccMeasToStripCl",
                    StripSpacePoints="ITkStripSpacePoints",
                    StripOverlapSpacePoints="ITkStripOverlapSpacePoints"))
            else:
                from ActsConfig.ActsSpacePointFormationConfig import ActsStripSpacePointFormationAlgCfg
                acc.merge(ActsStripSpacePointFormationAlgCfg(flags,
                    name=f"{flags.Tracking.ActiveConfig.extension}StripSpacePointFormationAlg",
                    StripClusters="ITkStripClusters",
                    StripSpacePoints="ITkStripSpacePoints",
                    StripOverlapSpacePoints="ITkStripOverlapSpacePoints"))

            clustersLocation = DataLocation.HOST

            # Truth (as configured in ITkActsDataPreparationCfg)
            # this truth must only be done if you do PRD and SpacePointformation
            # If you only do the latter (== running on ESD) then the needed input (simdata)
            # is not in ESD but the resulting truth (clustertruth) is already there ...
            if flags.Tracking.doTruth:
                from ActsConfig.ActsTruthConfig import ActsTruthAssociationAlgCfg, ActsTruthParticleHitCountAlgCfg
                acc.merge(ActsTruthAssociationAlgCfg(flags))
                acc.merge(ActsTruthParticleHitCountAlgCfg(flags))

        from ActsConfig.ActsSeedingConfig import ActsSeedingCfg
        acc.merge(ActsSeedingCfg(flags))
        seedsLocation = DataLocation.HOST


    # --- Track Reconstruction ---
    if flags.Acts.Device.doTrackReconstruction:

        if clustersLocation is not DataLocation.DEVICE or seedsLocation is not DataLocation.DEVICE:
            raise ValueError("Device track reconstruction requires device clusterization "
                "(flags.Acts.Device.doClusterization=True) and device seeding "
                "(flags.Acts.Device.doSeeding=True): it reads the traccc measurement "
                "and seed collections straight out of device memory and there is "
                "currently no host->device converter for these yet.")


        from ActsGPUMagField.ActsGPUMagFieldConfig import JSONDeviceMagFieldProviderSvcCfg
        acc.merge(JSONDeviceMagFieldProviderSvcCfg(flags,
            DeviceMagFieldObjectName="TracccMagneticField",
            HostMagFieldObjectName="TracccHostMagField",
        ))

        from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import DeviceTrkParamEstimationAlgCfg, DeviceTrackFindingAlgCfg

        # Use the defaults of the CPU TrackParamsEstimationTool, and the
        # same variance inflation flag (the traccc defaults differ, e.g. 1 degree
        # instead of 0.1 degree for phi and theta)
        from AthenaConfiguration.ComponentFactory import CompFactory
        cpuTpe = CompFactory.ActsTrk.TrackParamsEstimationTool
        cpuCovariance = {name: cpuTpe.getDefaultProperty(name)
                        for name in ("sigmaLoc0", "sigmaLoc1", "sigmaPhi", "sigmaTheta",
                                    "sigmaQOverP", "sigmaT0", "initialSigmaPtRel")}

        acc.merge(DeviceTrkParamEstimationAlgCfg(flags,
            InputTracccSpacepoints="TracccPixelSpacepointCollection",
            InputTracccMeasurements="TracccMeasurementCollection",
            InputTracccSeeds="TracccPixelSeedCollection",
            InputTracccMagField="TracccMagneticField",
            OutputTracccTrackParameters="TracccTrackParameterCollection",
            sigmaQOverPt=0.,  # the CPU tool has no q/pt term
            initialVarInflation=flags.Acts.initialVarInflation,
            **cpuCovariance,
        ))
        
        acc.merge(DeviceTrackFindingAlgCfg(flags,
            InputTracccMeasurements="TracccMeasurementCollection",
            InputTracccMagField="TracccMagneticField",
            InputTracccTrackParameters="TracccTrackParameterCollection",
            InputTracccDetectorGeometry="TracccDeviceDetectorGeometry",
            OutputTracccTracks="TracccTrackCollection",
            maxTrackCandidatesPerTrack = 32, # n max surfaces a track can encounter
            chi2Max = flags.Tracking.ActiveConfig.Xi2maxSigma[0]**2,
        ))

        # The Triton backend returns the raw tracks to be converted by the client
        if tritonMode is DeviceTritonMode.Server:
            return acc

        if clustersLocation is not DataLocation.DEVICE:
            acc.merge(TracccMeasurementConverterAlgCfg(flags,
                InputMeasurements="TracccMeasurementCollection",
                InputClusters="TracccClusterCollection",
                InputCells="TracccCellCollection",
                ConvertClustersWithCells = flags.Tracking.doTruth,
                OutputPixelClusters="ITkPixelClusters",
                OutputPixelSpacePoints="ITkPixelSpacePoints",
                OutputMeasToPixelSP="ITkTracccMeasToPixelSP",
                OutputMeasToStripCl="ITkTracccMeasToStripCl",
                OutputStripClusters="ITkStripClusters",
                GeoIdMapping="TracccGeometryIdMapping",
            ))

        from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccTrackConverterAlgCfg, TracccMeasurementConverterAlgCfg
        if clustersLocation is DataLocation.DEVICE:
            acc.merge(TracccMeasurementConverterAlgCfg(flags,
                    InputMeasurements="TracccMeasurementCollection",
                    InputClusters="TracccClusterCollection",
                    InputCells="TracccCellCollection",
                    ConvertClustersWithCells = flags.Tracking.doTruth,
                    OutputPixelClusters="ITkPixelClusters",
                    OutputPixelSpacePoints="ITkPixelSpacePoints",
                    OutputMeasToPixelSP="ITkTracccMeasToPixelSP",
                    OutputMeasToStripCl="ITkTracccMeasToStripCl",
                    OutputStripClusters="ITkStripClusters"
            ))

            # Keep the host SP keys consumed by secondary tracking passes.
            if (flags.Acts.Device.doStripSpacePointFormation
                    or flags.Tracking.ActiveConfig.useITkStripSeeding
                    or (flags.Acts.SpacePoints.doStrip
                        and not flags.Tracking.ActiveConfig.isSecondaryPass)):
                if flags.Acts.Device.doStripSpacePointFormation:
                    from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccStripSpacepointConverterAlgCfg
                    acc.merge(TracccStripSpacepointConverterAlgCfg(flags,
                        InputStripSpacepoints="TracccStripSpacepointCollection",
                        InputStripOverlapSpacepoints="TracccStripOverlapSpacepointCollection",
                        StripClusters="ITkStripClusters",
                        InputMeasToStripCl="ITkTracccMeasToStripCl",
                        StripSpacePoints="ITkStripSpacePoints",
                        StripOverlapSpacePoints="ITkStripOverlapSpacePoints"))
                else:
                    from ActsConfig.ActsSpacePointFormationConfig import ActsStripSpacePointFormationAlgCfg
                    acc.merge(ActsStripSpacePointFormationAlgCfg(flags,
                        name=f"{flags.Tracking.ActiveConfig.extension}StripSpacePointFormationAlg",
                        StripClusters="ITkStripClusters",
                        StripSpacePoints="ITkStripSpacePoints",
                        StripOverlapSpacePoints="ITkStripOverlapSpacePoints"))

        acc.merge(TracccTrackConverterAlgCfg(flags,
            InputPixelClusters="ITkPixelClusters",
            InputStripClusters="ITkStripClusters",
            InputMeasToPixelSP="ITkTracccMeasToPixelSP",
            InputMeasToStripCl="ITkTracccMeasToStripCl",
            InputTracks="TracccTrackCollection",
            OutputTracks=f"{flags.Tracking.ActiveConfig.extension}Tracks",
        ))



    else:

        # If clusterization was on device, need to copy the measurements to host first
        if clustersLocation is DataLocation.DEVICE:
            from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccMeasurementConverterAlgCfg
            acc.merge(TracccMeasurementConverterAlgCfg(flags,
                InputMeasurements="TracccMeasurementCollection",
                InputClusters="TracccClusterCollection",
                InputCells="TracccCellCollection",
                ConvertClustersWithCells = flags.Tracking.doTruth,
                OutputPixelClusters="ITkPixelClusters",
                OutputPixelSpacePoints="ITkPixelSpacePoints",
                OutputMeasToPixelSP="ITkTracccMeasToPixelSP",
                OutputMeasToStripCl="ITkTracccMeasToStripCl",
                OutputStripClusters="ITkStripClusters"
            ))
            if flags.Acts.Device.doStripSpacePointFormation:
                from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccStripSpacepointConverterAlgCfg
                acc.merge(TracccStripSpacepointConverterAlgCfg(flags,
                    InputStripSpacepoints="TracccStripSpacepointCollection",
                    InputStripOverlapSpacepoints="TracccStripOverlapSpacepointCollection",
                    StripClusters="ITkStripClusters",
                    InputMeasToStripCl="ITkTracccMeasToStripCl",
                    StripSpacePoints="ITkStripSpacePoints",
                    StripOverlapSpacePoints="ITkStripOverlapSpacePoints"))
            else:
                from ActsConfig.ActsSpacePointFormationConfig import ActsStripSpacePointFormationAlgCfg
                acc.merge(ActsStripSpacePointFormationAlgCfg(flags,
                    name=f"{flags.Tracking.ActiveConfig.extension}StripSpacePointFormationAlg",
                    StripClusters="ITkStripClusters",
                    StripSpacePoints="ITkStripSpacePoints",
                    StripOverlapSpacePoints="ITkStripOverlapSpacePoints"))
            clustersLocation = DataLocation.HOST

        ckfKwargs = {}
        if (seedsLocation is DataLocation.DEVICE and
                flags.Acts.Device.hostCKFInput is HostCKFInput.TrackParameters):
            # The seed track parameters are estimated on the device, and handed
            # to the CKF with the measurements of each seed instead of seeds&SPs.
            # Pixel seeds only for now.
            if flags.Tracking.ActiveConfig.useITkStripSeeding:
                print("Acts.Device.hostCKFInput=TrackParameters: the host CKF "
                      "starts from the device pixel seeds only, strip seeding is not run")

            acc.merge(ITkActsDeviceSeedParametersCfg(flags))
            ckfKwargs = dict(
                SeedLabels=["PPP"],
                SeedContainerKeys=[],
                TrackParamsEstimationTool=[],
                InitialParametersKeys=["ITkTracccSeedParameters"],
                SeedMeasurementsKeys=["ITkTracccSeedMeasurements"])
            seedsLocation = DataLocation.HOST

        elif seedsLocation is DataLocation.DEVICE:
            from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccSeedConverterAlgCfg

            acc.merge(TracccSeedConverterAlgCfg(flags,
                name="TracccSeedConverterAlg",
                InputSpacepointsDevice="TracccPixelSpacepointCollection",
                InputSpacepoints="ITkPixelSpacePoints",
                InputMeasToPixelSP="ITkTracccMeasToPixelSP",
                InputSeeds="TracccPixelSeedCollection",
                OutputSeeds=f'{flags.Tracking.ActiveConfig.extension}PixelSeeds'))
            seedsLocation = DataLocation.HOST
                            
        # CKF
        # default ACTS offline chain has strip seeding enabled, 
        # but the device path does not support strip seeding yet, 
        # throw exception if the user has enabled strip seeding
        
        if flags.Tracking.ActiveConfig.useITkStripSeeding:
            raise ValueError("Strip seeding is enabled in the configuration, but it is not supported on the device path. Turn it off using Tracking.ITkActsPass.useITkStripSeeding flag.")

        from ActsConfig.ActsTrackFindingConfig import ActsTrackFindingCfg
        acc.merge(ActsTrackFindingCfg(flags, **ckfKwargs))

        # Ambiguity Resolution
        if flags.Acts.doAmbiguityResolution:
            from ActsConfig.ActsTrackFindingConfig import ActsAmbiguityResolutionCfg
            acc.merge(ActsAmbiguityResolutionCfg(flags))

    if flags.Acts.Device.doStripSpacePointFormation:
        from ActsConfig.ActsPersistificationConfig import PersistifySpacePoints
        acc.merge(PersistifySpacePoints(flags,
            stripSpacePointCollections=["ITkStripSpacePoints", "ITkStripOverlapSpacePoints"]))

    acc.merge(ITkActsDeviceTrackRecoPostProcessingCfg(flags, previousExtension=previousExtension))
    return acc


def ITkActsDeviceSeedParametersCfg(flags,
                                   *,
                                   spacepoints="TracccPixelSpacepointCollection",
                                   measurements="TracccMeasurementCollection",
                                   seeds="TracccPixelSeedCollection",
                                   trackParameters="TracccTrackParameterCollection",
                                   outputParameters="ITkTracccSeedParameters",
                                   outputSeedMeasurements="ITkTracccSeedMeasurements"):
    """Device seeds -> track parameters estimated on the device -> initial
    parameters and seed measurements for the host CKF (InitialParametersKeys
    and SeedMeasurementsKeys of ActsTrackFindingCfg).

    Needs the host xAOD clusters and the measurement index maps of
    TracccMeasurementConverterAlg (ITkPixelClusters, ITkStripClusters,
    ITkTracccMeasToPixelSP, ITkTracccMeasToStripCl)."""
    acc = ComponentAccumulator()

    from ActsGPUMagField.ActsGPUMagFieldConfig import JSONDeviceMagFieldProviderSvcCfg
    acc.merge(JSONDeviceMagFieldProviderSvcCfg(flags,
        DeviceMagFieldObjectName="TracccMagneticField",
        HostMagFieldObjectName="TracccHostMagField",
    ))

    # The host CKF gets the same initial covariance as from the CPU parameter
    # estimation: the defaults of the CPU TrackParamsEstimationTool, and the
    # same variance inflation flag (the traccc defaults differ, e.g. 1 degree
    # instead of 0.1 degree for phi and theta)
    from AthenaConfiguration.ComponentFactory import CompFactory
    cpuTpe = CompFactory.ActsTrk.TrackParamsEstimationTool
    cpuCovariance = {name: cpuTpe.getDefaultProperty(name)
                     for name in ("sigmaLoc0", "sigmaLoc1", "sigmaPhi", "sigmaTheta",
                                  "sigmaQOverP", "sigmaT0", "initialSigmaPtRel")}

    from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import DeviceTrkParamEstimationAlgCfg
    acc.merge(DeviceTrkParamEstimationAlgCfg(flags,
        InputTracccSpacepoints=spacepoints,
        InputTracccMeasurements=measurements,
        InputTracccSeeds=seeds,
        InputTracccMagField="TracccMagneticField",
        OutputTracccTrackParameters=trackParameters,
        sigmaQOverPt=0.,  # the CPU tool has no q/pt term
        initialVarInflation=flags.Acts.initialVarInflation,
        **cpuCovariance,
    ))

    # The track parameters (reduced covariance) and the measurement indices of
    # each seed, packed on the device into one buffer and copied to the host in
    # a single copy (neither the device space points nor the seeds are copied
    # to the host), then converted on the host for the CKF
    from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccTrkParamConversionCfg
    acc.merge(TracccTrkParamConversionCfg(flags,
        InputTrackParameters=trackParameters,
        InputSpacepoints=spacepoints,
        InputSeeds=seeds,
        PackedTrkParams=f"{seeds}PackedTrkParams",
        InputPixelClusters="ITkPixelClusters",
        InputStripClusters="ITkStripClusters",
        InputMeasToPixelSP="ITkTracccMeasToPixelSP",
        InputMeasToStripCl="ITkTracccMeasToStripCl",
        OutputTrackParameters=outputParameters,
        OutputSeedMeasurements=outputSeedMeasurements,
    ))

    return acc


def ITkActsDeviceTrackRecoPostProcessingCfg(flags, *, previousExtension=None):
    """PRD association and truth for the tracks of the primary pass, once
    they are converted back to the host."""
    acc = ComponentAccumulator()

    # PRD association
    from ActsConfig.ActsPrdAssociationConfig import ActsPrdAssociationAlgCfg
    acc.merge(ActsPrdAssociationAlgCfg(flags,
                                       name = f'{flags.Tracking.ActiveConfig.extension}PrdAssociationAlg',
                                       previousActsExtension = previousExtension))

    # Truth
    if flags.Tracking.doTruth:

        # schedule association of measurements to truth particles
        from ActsConfig.ActsTruthConfig import ActsTruthAssociationAlgCfg, ActsTruthParticleHitCountAlgCfg
        acc.merge(ActsTruthAssociationAlgCfg(flags))
        acc.merge(ActsTruthParticleHitCountAlgCfg(flags))
        if flags.Acts.doTruthInspection:
            from ActsConfig.ActsInspectTruthContentConfig import ActsInspectTruthContentAlgCfg
            acc.merge(ActsInspectTruthContentAlgCfg(flags))

        # Run truth on CKF tracks
        # This is only necessary if we are asking for these tracks to be persistified with the
        # - flag: Tracking.ActiveConfig.storeSiSPSeededTracks set to True OR
        # - flag: flags.Acts.doAmbiguityResolution set to False
        if flags.Tracking.ActiveConfig.storeSiSPSeededTracks or not flags.Acts.doAmbiguityResolution:
            from ActsConfig.ActsTruthConfig import ActsTrackToTruthAssociationAlgCfg, ActsTrackFindingValidationAlgCfg
            acts_tracks = f"{flags.Tracking.ActiveConfig.extension}Tracks"
            acc.merge(ActsTrackToTruthAssociationAlgCfg(flags,
                                                        name = f"{acts_tracks}TrackToTruthAssociationAlg",
                                                        ACTSTracksLocation = acts_tracks,
                                                        AssociationMapOut = f"{acts_tracks}ToTruthParticleAssociation"))

            acc.merge(ActsTrackFindingValidationAlgCfg(flags,
                                                       name = f"{acts_tracks}TrackFindingValidationAlg",
                                                       TrackToTruthAssociationMap = f"{acts_tracks}ToTruthParticleAssociation"))

        # Run truth on the tracks from ambiguity resolution. This is only necessary if
        # - flag: flags.Acts.doAmbiguityResolution set to True
        if flags.Acts.doAmbiguityResolution:
            acts_tracks = f"{flags.Tracking.ActiveConfig.extension}ResolvedTracks"
            from ActsConfig.ActsTruthConfig import ActsTrackToTruthAssociationAlgCfg, ActsTrackFindingValidationAlgCfg
            acc.merge(ActsTrackToTruthAssociationAlgCfg(flags,
                                                        name = f"{acts_tracks}TrackToTruthAssociationAlg",
                                                        ACTSTracksLocation = acts_tracks,
                                                        AssociationMapOut = f"{acts_tracks}ToTruthParticleAssociation"))

            acc.merge(ActsTrackFindingValidationAlgCfg(flags,
                                                       name = f"{acts_tracks}TrackFindingValidationAlg",
                                                       TrackToTruthAssociationMap = f"{acts_tracks}ToTruthParticleAssociation"))

        # Extract track parameters from device seeds if requested
        if flags.Tracking.ActiveConfig.storeTrackSeeds and flags.Acts.Device.doSeeding: # for clustering only pipelines this is controlled via the ActsSeedingConfig file
            from ActsConfig.ActsSeedingConfig import ActsStoreTrackSeedsCfg
            from ActsConfig.ActsAnalysisConfig import ActsPixelSeedsToTrackParamsAlgCfg, ActsStripSeedsToTrackParamsAlgCfg
            processPixels = flags.Tracking.ActiveConfig.useITkPixelSeeding
            processStrips = flags.Tracking.ActiveConfig.useITkStripSeeding

            prefix = flags.Tracking.ActiveConfig.extension
            
            if flags.Acts.Device.doTrackReconstruction:
                from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccSeedConverterAlgCfg
                acc.merge(TracccSeedConverterAlgCfg(flags,
                    name="TracccSeedConverterAlg",
                    InputSpacepointsDevice="TracccPixelSpacepointCollection",
                    InputSpacepoints="ITkPixelSpacePoints",
                    InputMeasToPixelSP="ITkTracccMeasToPixelSP",
                    InputSeeds="TracccPixelSeedCollection",
                    OutputSeeds=f'{flags.Tracking.ActiveConfig.extension}PixelSeeds'))
            
            # Create track parameters before ActsStoreTrackSeedsCfg (following ActsSeedingCfg pattern)
            if processPixels:
                acc.merge(ActsPixelSeedsToTrackParamsAlgCfg(
                    flags,
                    name = prefix + 'PixelSeedsToTrackParamsAlg',
                    InputSeedContainerKey = prefix + 'PixelSeeds',
                    OutputTrackParamsCollectionKey = prefix + 'PixelEstimatedTrackParams'))
            if processStrips:
                acc.merge(ActsStripSeedsToTrackParamsAlgCfg(
                    flags,
                    name = prefix + 'StripSeedsToTrackParamsAlg',
                    InputSeedContainerKey = prefix + 'StripSeeds',
                    OutputTrackParamsCollectionKey = prefix + 'StripEstimatedTrackParams'))
                
            if processPixels:
                acc.merge(ActsStoreTrackSeedsCfg(flags,processPixels=True, processStrips=False))
            if processStrips:
                acc.merge(ActsStoreTrackSeedsCfg(flags,processPixels=False, processStrips=True))
            if processPixels and processStrips:
                acc.merge(ActsStoreTrackSeedsCfg(flags,processPixels=True, processStrips=True))
                
    return acc


def ITkActsDeviceSecondaryPassTrackRecoCfg(flags, *, previousExtension=None):
    """Secondary tracking pass with data preparation on the host and
    seeding and track finding on the device.

    The clusters and space points of the pass are prepared on the host from
    the objects of the previous pass (PRD association), converted to traccc
    measurements and spacepoints, and the seeds and tracks are reconstructed
    on the device. The tracks are converted back to an ACTS track container
    named as for the host reconstruction of the pass.
    """
    acc = ComponentAccumulator()

    if previousExtension is None:
        raise ValueError("A secondary pass on the device requires a previous pass")

    extension = flags.Tracking.ActiveConfig.extension
    prefix = f"ITk{extension.replace('Acts', '')}"
    pixelClusters = f"{prefix}PixelClusters"
    stripClusters = f"{prefix}StripClusters"

    if flags.Tracking.ActiveConfig.useITkPixelSeeding:
        raise ValueError("Pixel seeding on the device is not supported for secondary passes")
    if not flags.Tracking.ActiveConfig.useITkStripSeeding:
        raise ValueError("Secondary pass on the device requires strip seeding")

    print(f"Setting up GPU algorithms for the {extension} pass with {flags.Device.Backend.value} backend")

    # Setup traccc detector description objects — loads all device detector description data into detStore
    acc.merge(DeviceDetectorDescriptionCondAlgCfg(flags))

    from ActsGPUMagField.ActsGPUMagFieldConfig import JSONDeviceMagFieldProviderSvcCfg
    acc.merge(JSONDeviceMagFieldProviderSvcCfg(flags,
        DeviceMagFieldObjectName="TracccMagneticField",
        HostMagFieldObjectName="TracccHostMagField",
    ))

    # --- Data preparation on the host ---
    from InDetConfig.ITkActsDataPreparationConfig import ITkActsDataPreparationCfg
    acc.merge(ITkActsDataPreparationCfg(flags, previousExtension=previousExtension))

    # --- Conversion to traccc ---
    measurements = f"Traccc{extension}MeasurementCollection"
    measToPixelCluster = f"Traccc{extension}MeasToPixelCluster"
    measToStripCluster = f"Traccc{extension}MeasToStripCluster"
    stripSpacepoints = f"Traccc{extension}StripSpacepointCollection"

    from ActsGPUEventCnv.ActsGPUEventCnvConfig import (
        xAODToTracccMeasurementConverterAlgCfg,
        xAODToTracccSpacePointConverterAlgCfg,
    )
    acc.merge(xAODToTracccMeasurementConverterAlgCfg(flags,
        name=f"{extension}MeasurementConverterAlg",
        InputPixelClusters=pixelClusters,
        InputStripClusters=stripClusters,
        OutputTracccMeasurements=measurements,
        OutputMeasToPixelCluster=measToPixelCluster,
        OutputMeasToStripCluster=measToStripCluster,
    ))

    stripSpacePoints = [f"{prefix}StripSpacePoints"]
    if extension != "ActsConversion":
        stripSpacePoints += [f"{prefix}StripOverlapSpacePoints"]
    acc.merge(xAODToTracccSpacePointConverterAlgCfg(flags,
        name=f"{extension}StripSpacePointConverterAlg",
        InputSpacePoints=stripSpacePoints,
        InputMeasToCluster=measToStripCluster,
        OutputTracccSpacepoints=stripSpacepoints,
    ))

    # --- Seeding ---
    seeds = f"Traccc{extension}StripSeedCollection"
    from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import (
        DeviceLargeRadiusStripTripletSeedingAlgCfg,
        DeviceTrkParamEstimationAlgCfg,
        DeviceLargeRadiusTrackFindingAlgCfg,
    )
    acc.merge(DeviceLargeRadiusStripTripletSeedingAlgCfg(flags,
        name=f"{extension}DeviceStripTripletSeedingAlg",
        InputTracccPixelSpacepoints=stripSpacepoints,
        OutputTracccPixelSeeds=seeds,
    ))

    # --- Track Reconstruction ---
    trackParameters = f"Traccc{extension}TrackParameterCollection"
    tracccTracks = f"Traccc{extension}TrackCollection"
    acc.merge(DeviceTrkParamEstimationAlgCfg(flags,
        name=f"{extension}DeviceTrkParamEstimationAlg",
        InputTracccSpacepoints=stripSpacepoints,
        InputTracccMeasurements=measurements,
        InputTracccSeeds=seeds,
        InputTracccMagField="TracccMagneticField",
        InputTracccDetectorGeometry="TracccDeviceDetectorGeometry",
        OutputTracccTrackParameters=trackParameters,
    ))

    acc.merge(DeviceLargeRadiusTrackFindingAlgCfg(flags,
        name=f"{extension}DeviceTrackFindingAlg",
        InputTracccMeasurements=measurements,
        InputTracccMagField="TracccMagneticField",
        InputTracccTrackParameters=trackParameters,
        InputTracccDetectorGeometry="TracccDeviceDetectorGeometry",
        OutputTracccTracks=tracccTracks,
    ))

    # The measurement to cluster maps hold the index of the cluster in its
    # owning container, so the tracks are resolved against the primary pass
    # cluster containers rather than the views of this pass
    from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccTrackConverterAlgCfg
    acc.merge(TracccTrackConverterAlgCfg(flags,
        name=f"{extension}TracccTrackConverterAlg",
        InputPixelClusters="ITkPixelClusters",
        InputStripClusters="ITkStripClusters",
        InputMeasToPixelSP=measToPixelCluster,
        InputMeasToStripCl=measToStripCluster,
        InputTracks=tracccTracks,
        OutputTracks=f"{extension}Tracks",
        HostDetectorName="TracccHostDetectorGeometry",
    ))

    # Ambiguity Resolution
    if flags.Acts.doAmbiguityResolution:
        from ActsConfig.ActsTrackFindingConfig import ActsAmbiguityResolutionCfg
        acc.merge(ActsAmbiguityResolutionCfg(flags))

    # PRD association
    from ActsConfig.ActsPrdAssociationConfig import ActsPrdAssociationAlgCfg
    acc.merge(ActsPrdAssociationAlgCfg(flags,
                                       name = f'{extension}PrdAssociationAlg',
                                       previousActsExtension = previousExtension))

    # Truth
    if flags.Tracking.doTruth:
        from ActsConfig.ActsTruthConfig import ActsTrackToTruthAssociationAlgCfg, ActsTrackFindingValidationAlgCfg
        if flags.Tracking.ActiveConfig.storeSiSPSeededTracks or not flags.Acts.doAmbiguityResolution:
            acts_tracks = f"{extension}Tracks"
            acc.merge(ActsTrackToTruthAssociationAlgCfg(flags,
                                                        name = f"{acts_tracks}TrackToTruthAssociationAlg",
                                                        ACTSTracksLocation = acts_tracks,
                                                        AssociationMapOut = f"{acts_tracks}ToTruthParticleAssociation"))
            acc.merge(ActsTrackFindingValidationAlgCfg(flags,
                                                       name = f"{acts_tracks}TrackFindingValidationAlg",
                                                       TrackToTruthAssociationMap = f"{acts_tracks}ToTruthParticleAssociation"))

        if flags.Acts.doAmbiguityResolution:
            acts_tracks = f"{extension}ResolvedTracks"
            acc.merge(ActsTrackToTruthAssociationAlgCfg(flags,
                                                        name = f"{acts_tracks}TrackToTruthAssociationAlg",
                                                        ACTSTracksLocation = acts_tracks,
                                                        AssociationMapOut = f"{acts_tracks}ToTruthParticleAssociation"))
            acc.merge(ActsTrackFindingValidationAlgCfg(flags,
                                                       name = f"{acts_tracks}TrackFindingValidationAlg",
                                                       TrackToTruthAssociationMap = f"{acts_tracks}ToTruthParticleAssociation"))

    return acc
