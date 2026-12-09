#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from TrigInDetConfig.InnerTrackerTrigSequence import InnerTrackerTrigSequence
from AthenaConfiguration.AthConfigFlags import AthConfigFlags
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaCommon.Logging import logging
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import FlagEnum

class DataLocation(FlagEnum):
    HOST   = "host"    # Athena objects on CPU
    DEVICE = "device"  # Traccc buffers on GPU

doTruth = False

class AccelTrackTrigSequence(InnerTrackerTrigSequence):
  def __init__(self, flags : AthConfigFlags, signature : str, rois : str, inView : str):
    super().__init__(flags, signature,rois,inView)
    self.log = logging.getLogger("AccelTrigTrigSequence")
    self.log.info(f"EFTracking signature: {self.signature} rois: {self.rois} inview: {self.inView}")
    self.log.info(f"AOD config: {self.flags.Trigger.AODEDMSet}")
  def sequence(self, recoType : str) -> ComponentAccumulator:
    """ main method to instantiate tracking in the trigger menu
        recoType can be used to generate a specific step. The pattern recognition
        and production of xAOD trackparticles should happen in FastTrackFinder step
    """
    ca = ComponentAccumulator()

    from xAODTruthCnv.xAODTruthCnvConfig import GEN_AOD2xAODCfg
    ca.merge(GEN_AOD2xAODCfg(self.flags))
    
    pipeline = str(self.flags.Trigger.EFTrackPipeline).upper()

    if self.inView:
      #to invoke VDV to make sure RoI and other info is available in view
      self.log.info(f"Inside view '{self.inView}', configuring ViewDataVerifier (pipeline={pipeline}).")
      match pipeline:
        case "F100":
          self.log.info(f"Configuring ViewDataVerifier for F100 pipeline in view '{self.inView}'")
          ca.merge(self.viewDataVerifierFPGA())
          pass 
        case "G200":
          self.log.info(f"Configuring ViewDataVerifier for G200 pipeline in view '{self.inView}'")
          ca.merge(self.viewDataVerifierGPU())
          pass
    else:
      self.log.info("Not inside view, skipping ViewDataVerifier configuration adding SGInputLoader instead")

      # Add SGInputLoader 
      if self.flags.Input.isMC:
        self.log.info(f"Added SGInputLoader for view '{self.inView}' (MC data)")
        from SGComps.SGInputLoaderConfig import SGInputLoaderCfg
        sgil_load = [('PixelRDO_Container', 'StoreGateSvc+ITkPixelRDOs'),
                    ('SCT_RDO_Container', 'StoreGateSvc+ITkStripRDOs'),
                    ('InDetSimDataCollection', 'ITkPixelSDO_Map'),
                    ('InDetSimDataCollection' , 'StoreGateSvc+ITkStripSDO_Map'),
                    ( 'McEventCollection' , 'StoreGateSvc+TruthEvent' )]
        ca.merge(SGInputLoaderCfg(self.flags, Load=sgil_load))


    #if there is need for splitting of the sequence in steps it can be added here
    if recoType =="FastTrackFinder":
      ca.merge(self.trackFinding())

    return ca
  
  def addSuffixToName(self, name : str) -> str:
    """ Adds the signature as suffix to a container or algorithm name (e.g. ITkPixelClusters_muon), as in ActsTrigSequence """
    return f"{name}_{self.signature}"

  def g200(self) -> ComponentAccumulator:

    ca = ComponentAccumulator()
    
    from ActsGPUGeometry.ActsGPUGeometryConfig import DeviceDetectorDescriptionCondAlgCfg
    ca.merge(DeviceDetectorDescriptionCondAlgCfg(self.flags))

    # setup RDO converter
    if self.flags.Acts.EDM.PhaseII :
        from ActsConfig.ActsPhaseIIRawDataEdmConfig import (
            PhaseIIPixelRawDataContainerCfg,
            PhaseIIStripRawDataContainerCfg,
        )
        ca.merge(PhaseIIPixelRawDataContainerCfg(self.flags))
        ca.merge(PhaseIIStripRawDataContainerCfg(self.flags))
        from ActsGPUEventCnv.ActsGPUEventCnvConfig import PhaseIIRDOtoTracccCellConverterAlgCfg
        ca.merge(PhaseIIRDOtoTracccCellConverterAlgCfg(self.flags,
            name=self.addSuffixToName("RDOtoTracccCellConverterAlg"),
            TracccCells = self.addSuffixToName("TracccCellCollection"),
            ))
    else:
        from ActsGPUEventCnv.ActsGPUEventCnvConfig import RDOtoTracccCellConverterAlgCfg
        ca.merge(RDOtoTracccCellConverterAlgCfg(self.flags,
            name=self.addSuffixToName("RDOtoTracccCellConverterAlg"),
            RoIs=self.rois,
            isRoI_Seeded= (False if self.signature == "fullScan" else True),
            TracccCells = self.addSuffixToName("TracccCellCollection"),
            ))

    # setup traccc clusterization
    from ActsGPUDataPreparation.ActsGPUDataPreparationConfig import DeviceClusterizationAlgCfg
    ca.merge(DeviceClusterizationAlgCfg(self.flags,
        name=self.addSuffixToName("DeviceClusterizationAlg"),
        InputTracccCells=self.addSuffixToName("TracccCellCollection"),
        OutputTracccMeasurements=self.addSuffixToName("TracccMeasurementCollection"),
        OutputTracccClusters=self.addSuffixToName("TracccClusterCollection"),
        RetrieveClusterCells=self.flags.Tracking.doTruth,
        previousExtension=None,
        ))
    clustersLocation = DataLocation.DEVICE

    # --- Seeding ---
    if self.flags.Acts.Device.doSeeding:

        if clustersLocation is not DataLocation.DEVICE:
            raise ValueError("Device seeding requires device clusterization "
                "(self.flags.Acts.Device.doClusterization=True): it reads the "
                "traccc measurement collection straight out of device memory "
                "and there is currently no host->device measurement converter.")

        # Pixel space point formation on device
        from ActsGPUDataPreparation.ActsGPUDataPreparationConfig import DeviceSPFormationAlgCfg
        ca.merge(DeviceSPFormationAlgCfg(self.flags,
            name=self.addSuffixToName("DeviceSPFormationAlg"),
            InputTracccMeasurements=self.addSuffixToName("TracccMeasurementCollection"),
            OutputTracccPixelSpacepoints=self.addSuffixToName("TracccPixelSpacepointCollection"),
            ))

        from ActsConfig.ActsConfigFlags import SeedingStrategy

        if self.flags.Acts.Device.seedingStrategy is SeedingStrategy.Gbts:
            from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import DeviceGBTSSeedingAlgCfg
            ca.merge(DeviceGBTSSeedingAlgCfg(self.flags,
                name=self.addSuffixToName("DeviceGBTSSeedingAlg"),
                InputTracccPixelSpacepoints=self.addSuffixToName("TracccPixelSpacepointCollection"),
                InputTracccMeasurements=self.addSuffixToName("TracccMeasurementCollection"),
                OutputTracccPixelSeeds=self.addSuffixToName("TracccPixelSeedCollection")))
        else:
            from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import DeviceTripletSeedingAlgCfg
            ca.merge(DeviceTripletSeedingAlgCfg(self.flags,
                name=self.addSuffixToName("DeviceTripletSeedingAlg"),
                InputTracccPixelSpacepoints=self.addSuffixToName("TracccPixelSpacepointCollection"),
                OutputTracccPixelSeeds=self.addSuffixToName("TracccPixelSeedCollection")))

        seedsLocation = DataLocation.DEVICE

    else:

        # If clusterization was on device, need to copy them to host first
        # and schedule space point formation
        if clustersLocation is DataLocation.DEVICE:
            from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccMeasurementConverterAlgCfg
            ca.merge(TracccMeasurementConverterAlgCfg(self.flags,
                name=self.addSuffixToName("TracccMeasurementConverterAlg"),
                InputMeasurements=self.addSuffixToName("TracccMeasurementCollection"),
                InputClusters=self.addSuffixToName("TracccClusterCollection"),
                InputCells=self.addSuffixToName("TracccCellCollection"),
                ConvertClustersWithCells = self.flags.Tracking.doTruth,
                OutputPixelSpacePoints=self.addSuffixToName("ITkPixelSpacepoints"),
                OutputPixelClusters=self.addSuffixToName("ITkPixelClusters"),
                OutputMeasToPixelSP=self.addSuffixToName("ITkTracccMeasToPixelSP"),
                OutputMeasToStripCl=self.addSuffixToName("ITkTracccMeasToStripCl"),
                OutputStripClusters=self.addSuffixToName("ITkStripClusters")
            ))

            from ActsConfig.ActsSpacePointFormationConfig import ActsStripSpacePointFormationAlgCfg
            ca.merge(ActsStripSpacePointFormationAlgCfg(self.flags,
                name=self.addSuffixToName("StripSpacePointFormationAlg"),
                StripClusters=self.addSuffixToName("ITkStripClusters"),
                StripSpacePoints=self.addSuffixToName("ITkStripSpacepoints"),
                StripOverlapSpacePoints=self.addSuffixToName("ITkStripOverlapSpacepoints")))

            clustersLocation = DataLocation.HOST

            # Truth (as configured in ITkActsDataPreparationCfg)
            # this truth must only be done if you do PRD and SpacePointformation
            # If you only do the latter (== running on ESD) then the needed input (simdata)
            # is not in ESD but the resulting truth (clustertruth) is already there ...
            if self.flags.Tracking.doTruth:
                from ActsConfig.ActsTruthConfig import ActsTruthAssociationAlgCfg, ActsTruthParticleHitCountAlgCfg
                ca.merge(ActsTruthAssociationAlgCfg(self.flags, **{
                    "PixelClusterToTruthAssociationAlg.Measurements": self.addSuffixToName("ITkPixelClusters"),
                    "StripClusterToTruthAssociationAlg.Measurements": self.addSuffixToName("ITkStripClusters")}))
                ca.merge(ActsTruthParticleHitCountAlgCfg(self.flags))

        # Pixel seeds only (as in ActsTrigSequence): the CKF uses no strip seeds
        from ActsConfig.ActsSeedingConfig import ActsPixelSeedingAlgCfg
        ca.merge(ActsPixelSeedingAlgCfg(self.flags,
            name=self.addSuffixToName("PixelSeedingAlg"),
            InputSpacePoints=[self.addSuffixToName("ITkPixelSpacepoints")],
            OutputSeeds=self.addSuffixToName("PixelSeeds")))
        seedsLocation = DataLocation.HOST


    # --- Track Reconstruction ---
    if self.flags.Acts.Device.doTrackReconstruction:

        if clustersLocation is not DataLocation.DEVICE or seedsLocation is not DataLocation.DEVICE:
            raise ValueError("Device track reconstruction requires device clusterization "
                "(flags.Acts.Device.doClusterization=True) and device seeding "
                "(flags.Acts.Device.doSeeding=True): it reads the traccc measurement "
                "and seed collections straight out of device memory and there is "
                "currently no host->device converter for these yet.")


        from ActsGPUMagField.ActsGPUMagFieldConfig import JSONDeviceMagFieldProviderSvcCfg
        ca.merge(JSONDeviceMagFieldProviderSvcCfg(self.flags,
            DeviceMagFieldObjectName="TracccMagneticField",
            HostMagFieldObjectName="TracccHostMagField",
        ))

        from ActsGPUPatternRecognition.ActsGPUPatternRecognitionConfig import DeviceTrkParamEstimationAlgCfg, DeviceTrackFindingAlgCfg
        ca.merge(DeviceTrkParamEstimationAlgCfg(self.flags,
            name=self.addSuffixToName("DeviceTrkParamEstimationAlg"),
            InputTracccSpacepoints=self.addSuffixToName("TracccPixelSpacepointCollection"),
            InputTracccMeasurements=self.addSuffixToName("TracccMeasurementCollection"),
            InputTracccSeeds=self.addSuffixToName("TracccPixelSeedCollection"),
            InputTracccMagField="TracccMagneticField",
            OutputTracccTrackParameters=self.addSuffixToName("TracccTrackParameterCollection"),
        ))

        ca.merge(DeviceTrackFindingAlgCfg(self.flags,
            name=self.addSuffixToName("DeviceTrackFindingAlg"),
            InputTracccMeasurements=self.addSuffixToName("TracccMeasurementCollection"),
            InputTracccMagField="TracccMagneticField",
            InputTracccTrackParameters=self.addSuffixToName("TracccTrackParameterCollection"),
            InputTracccDetectorGeometry="TracccDeviceDetectorGeometry",
            OutputTracccTracks=self.addSuffixToName("TracccTrackCollection"),
        ))
        from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccMeasurementConverterAlgCfg
        if clustersLocation is not DataLocation.DEVICE:
            ca.merge(TracccMeasurementConverterAlgCfg(self.flags,
                name=self.addSuffixToName("TracccMeasurementConverterAlg"),
                InputMeasurements=self.addSuffixToName("TracccMeasurementCollection"),
                InputClusters=self.addSuffixToName("TracccClusterCollection"),
                InputCells=self.addSuffixToName("TracccCellCollection"),
                ConvertClustersWithCells = self.flags.Tracking.doTruth,
                OutputPixelClusters=self.addSuffixToName("ITkPixelClusters"),
                OutputPixelSpacePoints=self.addSuffixToName("ITkPixelSpacepoints"),
                OutputMeasToPixelSP=self.addSuffixToName("ITkTracccMeasToPixelSP"),
                OutputMeasToStripCl=self.addSuffixToName("ITkTracccMeasToStripCl"),
                OutputStripClusters=self.addSuffixToName("ITkStripClusters"),
                GeoIdMapping="TracccGeoIdMapping",
            ))

        from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccTrackConverterAlgCfg
        if clustersLocation is DataLocation.DEVICE:
            ca.merge(TracccMeasurementConverterAlgCfg(self.flags,
                    name=self.addSuffixToName("TracccMeasurementConverterAlg"),
                    InputMeasurements=self.addSuffixToName("TracccMeasurementCollection"),
                    InputClusters=self.addSuffixToName("TracccClusterCollection"),
                    InputCells=self.addSuffixToName("TracccCellCollection"),
                    ConvertClustersWithCells = self.flags.Tracking.doTruth,
                    OutputPixelClusters=self.addSuffixToName("ITkPixelClusters"),
                    OutputPixelSpacePoints=self.addSuffixToName("ITkPixelSpacepoints"),
                    OutputMeasToPixelSP=self.addSuffixToName("ITkTracccMeasToPixelSP"),
                    OutputMeasToStripCl=self.addSuffixToName("ITkTracccMeasToStripCl"),
                    OutputStripClusters=self.addSuffixToName("ITkStripClusters")
            ))

            # Strip clusters were just produced above, but nothing forms strip
            # space points on the device path — mirror the host-side flow
            if self.flags.Tracking.ActiveConfig.useITkStripSeeding or (self.flags.Acts.SpacePoints.doStrip and not self.flags.Tracking.ActiveConfig.isSecondaryPass):
                from ActsConfig.ActsSpacePointFormationConfig import ActsStripSpacePointFormationAlgCfg
                ca.merge(ActsStripSpacePointFormationAlgCfg(self.flags,
                    name=self.addSuffixToName("StripSpacePointFormationAlg"),
                    StripClusters=self.addSuffixToName("ITkStripClusters"),
                    StripSpacePoints=self.addSuffixToName("ITkStripSpacepoints"),
                    StripOverlapSpacePoints=self.addSuffixToName("ITkStripOverlapSpacepoints")))

        from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg
        ca.merge(ActsTrackingGeometrySvcCfg(self.flags))

        ca.merge(TracccTrackConverterAlgCfg(self.flags,
            name=self.addSuffixToName("TracccTrackConverterAlg"),
            InputPixelClusters=self.addSuffixToName("ITkPixelClusters"),
            InputStripClusters=self.addSuffixToName("ITkStripClusters"),
            InputMeasToPixelSP=self.addSuffixToName("ITkTracccMeasToPixelSP"),
            InputMeasToStripCl=self.addSuffixToName("ITkTracccMeasToStripCl"),
            InputTracks=self.addSuffixToName("TracccTrackCollection"),
            OutputTracks=self.flags.Tracking.ActiveConfig.actsTracks_FTF,
        ))

        # Convert ActsTrk::TrackContainer to xAOD::TrackParticleContainer
        from ActsConfig.ActsEventCnvConfig import ActsTrackToTrackParticleCnvAlgCfg
        ca.merge(ActsTrackToTrackParticleCnvAlgCfg(self.flags, name=self.addSuffixToName("ActsTracccTrackToTrackParticleCnvAlgSeqFTF"),
                                                ACTSTracksLocation=[self.flags.Tracking.ActiveConfig.actsTracks_FTF],
                                                TrackParticlesOutKey=self.flags.Tracking.ActiveConfig.tracks_FTF))

        
    #-----flags.Acts.Device.doTrackReconstruction =False ---
    else:
      
      actsTracks = self.flags.Tracking.ActiveConfig.actsTracks_FTF
      # With ambiguity resolution, the CKF writes an intermediate container that the solver resolves into actsTracks
      ckfTracks = self.addSuffixToName("Tracks") if self.flags.Acts.doAmbiguityResolution else actsTracks

      # If clusterization was on device, need to copy the measurements to host first
      if clustersLocation is DataLocation.DEVICE:
        from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccMeasurementConverterAlgCfg
        ca.merge(TracccMeasurementConverterAlgCfg(self.flags,
            name=self.addSuffixToName("TracccMeasurementConverterAlg"),
            InputMeasurements=self.addSuffixToName("TracccMeasurementCollection"),
            InputClusters=self.addSuffixToName("TracccClusterCollection"),
            InputCells=self.addSuffixToName("TracccCellCollection"),
            ConvertClustersWithCells = self.flags.Tracking.doTruth,
            OutputPixelClusters=self.addSuffixToName("ITkPixelClusters"),
            OutputPixelSpacePoints=self.addSuffixToName("ITkPixelSpacepoints"),
            OutputMeasToPixelSP=self.addSuffixToName("ITkTracccMeasToPixelSP"),
            OutputMeasToStripCl=self.addSuffixToName("ITkTracccMeasToStripCl"),
            OutputStripClusters=self.addSuffixToName("ITkStripClusters")
        ))
        from ActsConfig.ActsSpacePointFormationConfig import ActsStripSpacePointFormationAlgCfg
        ca.merge(ActsStripSpacePointFormationAlgCfg(self.flags,
            name=self.addSuffixToName("StripSpacePointFormationAlg"),
            StripClusters=self.addSuffixToName("ITkStripClusters"),
            StripSpacePoints=self.addSuffixToName("ITkStripSpacepoints"),
            StripOverlapSpacePoints=self.addSuffixToName("ITkStripOverlapSpacepoints")))
        clustersLocation = DataLocation.HOST

      if seedsLocation is DataLocation.DEVICE:
        from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccSeedConverterAlgCfg
        
        ca.merge(TracccSeedConverterAlgCfg(self.flags,
            name=self.addSuffixToName("TracccSeedConverterAlg"),
            InputSpacepointsDevice=self.addSuffixToName("TracccPixelSpacepointCollection"),
            InputSpacepoints=self.addSuffixToName("ITkPixelSpacepoints"),
            InputMeasToPixelSP=self.addSuffixToName("ITkTracccMeasToPixelSP"),
            InputSeeds=self.addSuffixToName("TracccPixelSeedCollection"),
            OutputSeeds=self.addSuffixToName("PixelSeeds")))
        seedsLocation = DataLocation.HOST
                      
      # CKF
      # LRT uses seed refit (for now)
      extra_tf_kwargs = {}
      if self.flags.Tracking.ActiveConfig.isLRT:
          extra_tf_kwargs["refitSeeds"] = True

      from ActsConfig.ActsTrackParamsEstimationConfig import ActsTrackParamsEstimationToolCfg
      from ActsConfig.ActsTrackFindingConfig import ActsMainTrackFindingAlgCfg
      ca.merge(ActsMainTrackFindingAlgCfg(self.flags,
                                          name=self.addSuffixToName("ActsTrackFindingAlg"),
                                          ACTSTracksLocation=ckfTracks,
                                          SeedLabels=["PPP"],
                                          SeedContainerKeys=[self.addSuffixToName("PixelSeeds")],
                                          UncalibratedMeasurementContainerKeys=[self.addSuffixToName("ITkPixelClusters"), self.addSuffixToName("ITkStripClusters")],
                                          TrackParamsEstimationTool=[ca.popToolsAndMerge(ActsTrackParamsEstimationToolCfg(self.flags, **extra_tf_kwargs))]))

      # Ambiguity resolution
      if self.flags.Acts.doAmbiguityResolution:
          from ActsConfig.ActsTrackFindingConfig import ActsAmbiguityResolutionCfg
          ca.merge(ActsAmbiguityResolutionCfg(self.flags, TracksLocation=ckfTracks, ResolvedTracksLocation=actsTracks))

      # ActsTrk::TrackContainer to xAOD::TrackParticleContainer conversion
      from ActsConfig.ActsEventCnvConfig import ActsTrackToTrackParticleCnvAlgCfg
      ca.merge(ActsTrackToTrackParticleCnvAlgCfg(self.flags,
                                                 name=self.addSuffixToName("ActsTracccTrackToTrackParticleCnvAlgSeqFTF"),
                                                 ACTSTracksLocation=[actsTracks],
                                                 TrackParticlesOutKey=self.flags.Tracking.ActiveConfig.tracks_FTF))

    return ca

  def g200_precision(self) -> ComponentAccumulator:
    ca = ComponentAccumulator()
    if self.inView:

      verifier = CompFactory.AthViews.ViewDataVerifier( name = self.addSuffixToName('VDVInDetPrecision'),
                                                    DataObjects= {('InDet::SiDetectorElementStatus', 'StoreGateSvc+ITkPixelDetectorElementStatus'),
                                                                  ('InDet::SiDetectorElementStatus', 'StoreGateSvc+ITkStripDetectorElementStatus'),
                                                                  ('xAOD::StripClusterContainer' , 'StoreGateSvc+'+self.addSuffixToName('ITkStripClusters') ),
                                                                  ('xAOD::PixelClusterContainer' , 'StoreGateSvc+'+self.addSuffixToName('ITkPixelClusters') ),
                                                                  ('ActsTrk::GeometryContext' , 'StoreGateSvc+ActsAlignment' ),
                                                                })

      ca.addEventAlgo(verifier)

    # Convert Acts tracks to xAOD TrackParticles for ID trigger, since there is no "precision tracking" so far
    from ActsConfig.ActsEventCnvConfig import ActsTrackToTrackParticleCnvAlgCfg
    ca.merge(ActsTrackToTrackParticleCnvAlgCfg(self.flags, name=self.addSuffixToName("ActsTracccTrackToTrackParticleCnvAlgSeqIDtrig"),
                                                  ACTSTracksLocation=[self.flags.Tracking.ActiveConfig.actsTracks_FTF],
                                                  TrackParticlesOutKey=self.flags.Tracking.ActiveConfig.tracks_IDTrig) )

    return ca


  def f100(self) -> ComponentAccumulator:
    import EFTrackConfig.F100Config as F100Config
    from TrigInDetConfig.ActsTrigSequence import ActsTrigSequence

    ca = ComponentAccumulator()

    seq = ActsTrigSequence(self.flags, self.signature, self.rois, self.inView)

    ca.merge(F100Config.dataPreparation(self.flags, self.signature, self.inView, self.rois))
    ca.merge(seq.fastTrackFinder())

    return ca
  
  def f100_precision(self) -> ComponentAccumulator:
    from TrigInDetConfig.ActsTrigSequence import ActsTrigSequence

    ca = ComponentAccumulator()

    seq = ActsTrigSequence(self.flags, self.signature, self.rois, self.inView)

    #this does not require new data preparation of its own
    ca.merge(seq.sequenceAfterPattern())

    return ca

  def viewDataVerifierGPU(self, viewVerifier='IDViewDataVerifier', extra_data_objects=None) -> ComponentAccumulator:
    
    from AthenaConfiguration.ComponentFactory import CompFactory
    acc = ComponentAccumulator()
     
    viewDataVerifier = CompFactory.AthViews.ViewDataVerifier("TrackingRDOViewDataVerifier")
          
    # Base data objects that are always needed
    base_data_objects = [
      # Add Acts geometry context required by Acts-based algorithms
      ('ActsGeometryContext', 'StoreGateSvc+ActsAlignment'),
      ('ActsTrk::GeometryContext' , 'StoreGateSvc+ActsAlignment'),
      # RDO containers
      ('PixelRDO_Container', 'StoreGateSvc+ITkPixelRDOs'),
      ('SCT_RDO_Container', 'StoreGateSvc+ITkStripRDOs'),
      ('PixelRDO_Cache', 'PixRDOCache'),
      ('SCT_RDO_Cache', 'SctRDOCache'),
      ('InDet::SiDetectorElementStatus', 'StoreGateSvc+ITkPixelDetectorElementStatus'),
      ('InDet::SiDetectorElementStatus', 'StoreGateSvc+ITkStripDetectorElementStatus'),
      ('TrigRoiDescriptorCollection', str(self.rois)),
      ('xAOD::EventInfo', 'StoreGateSvc+EventInfo'),
      ('xAOD::EventInfo', 'EventInfo'),
      ('TagInfo', 'DetectorStore+ProcessingTags' ),
      ('xAOD::TruthEventContainer', 'StoreGateSvc+TruthEvents'),
      ('xAOD::TruthParticleContainer' , 'StoreGateSvc+TruthParticles' ),
      ('McEventCollection' , 'StoreGateSvc+TruthEvent' ),
    ]
    
    # Add SGInputLoader 
    if self.flags.Input.isMC:
      self.log.info(f"Added SGInputLoader for view '{self.inView}' (MC data)")
      from SGComps.SGInputLoaderConfig import SGInputLoaderCfg
      sgil_load = [('PixelRDO_Container', 'StoreGateSvc+ITkPixelRDOs'),
                  ('SCT_RDO_Container', 'StoreGateSvc+ITkStripRDOs'),
                  ('InDetSimDataCollection', 'ITkPixelSDO_Map'),
                  ('InDetSimDataCollection' , 'StoreGateSvc+ITkStripSDO_Map'),
                  ( 'McEventCollection' , 'StoreGateSvc+TruthEvent' )]
      acc.merge(SGInputLoaderCfg(self.flags, Load=sgil_load))

    if doTruth:
      base_data_objects.extend([
        ('InDetSimDataCollection', 'StoreGateSvc+ITkPixelSDO_Map'),
        ('InDetSimDataCollection', 'StoreGateSvc+ITkStripSDO_Map'),
      ])
      
    if extra_data_objects:
      base_data_objects.extend(extra_data_objects)
    
    viewDataVerifier.DataObjects = base_data_objects
    viewDataVerifier.name= self.addSuffixToName(viewVerifier)    
    acc.addEventAlgo(viewDataVerifier, primary=True)
      
    return acc

  def trackFinding(self) -> ComponentAccumulator:
    ca = ComponentAccumulator()

    pipeline = str(self.flags.Trigger.EFTrackPipeline).upper()

    match pipeline:
      case "F100":
        ca.merge(self.f100())
        pass 
      case "G200":
        ca.merge(self.g200())
        pass
      case _:
        pass


    return ca

  def sequenceAfterPattern(self, rois="") -> ComponentAccumulator:
    """ this method is used by the menu to generate precision tracking step.
        for AccelTrackTrigSequence it should just make tracks from pattern available again
    """
    ca = ComponentAccumulator()

    pipeline = str(self.flags.Trigger.EFTrackPipeline).upper()

    match pipeline:
      case "F100":
        ca.merge(self.f100_precision())
        pass 
      case "G200":
        ca.merge(self.g200_precision())
        pass
      case _:
        pass
            
    return ca

  def viewDataVerifierFPGA(self, viewVerifier='IDViewDataVerifier') -> ComponentAccumulator:

      acc = ComponentAccumulator()

      ViewDataVerifier = CompFactory.AthViews.ViewDataVerifier( 
          name = self.addSuffixToName(viewVerifier),
          DataObjects= {('xAOD::EventInfo', 'StoreGateSvc+EventInfo'),
                        ('PixelRDO_Cache', 'PixRDOCache'),
                        ('SCT_RDO_Cache', 'SctRDOCache'),
                        #enable later when BS ready
                        #( 'IDCInDetBSErrContainer_Cache' , self.flags.Trigger.ITkTracking.PixBSErrCacheKey ),
                        #( 'IDCInDetBSErrContainer_Cache' , self.flags.Trigger.ITkTracking.SCTBSErrCacheKey ),
                        #( 'IDCInDetBSErrContainer_Cache' , self.flags.Trigger.ITkTracking.SCTFlaggedCondCacheKey ),
                        ('xAOD::EventInfo', 'EventInfo'),
                        ('ActsTrk::GeometryContext' , 'StoreGateSvc+ActsAlignment' ),
                        ('TrigRoiDescriptorCollection', str(self.rois)),
                        ( 'TagInfo' , 'DetectorStore+ProcessingTags' )} )

      if self.flags.Input.isMC:
          ViewDataVerifier.DataObjects |= {( 'PixelRDO_Container' , 'StoreGateSvc+ITkPixelRDOs' ),
                                           ( 'SCT_RDO_Container' , 'StoreGateSvc+ITkStripRDOs' ),
                                           ( 'InDetSimDataCollection' , 'ITkPixelSDO_Map'),
                        ('ActsTrk::GeometryContext' , 'StoreGateSvc+ActsAlignment' )}
          from SGComps.SGInputLoaderConfig import SGInputLoaderCfg
          sgil_load = [( 'PixelRDO_Container' , 'StoreGateSvc+ITkPixelRDOs' ),
                      ( 'SCT_RDO_Container' , 'StoreGateSvc+ITkStripRDOs' ),
                      ( 'InDetSimDataCollection' , 'ITkPixelSDO_Map'),]
          acc.merge(SGInputLoaderCfg(self.flags, Load=sgil_load))

      ViewDataVerifier.DataObjects |= {
        ('InDet::SiDetectorElementStatus' ,   'StoreGateSvc+ITkPixelDetectorElementStatus' ),
        ('InDet::SiDetectorElementStatus' , 'StoreGateSvc+ITkStripDetectorElementStatus' ),
      }

      acc.addEventAlgo(ViewDataVerifier)
      return acc
    
