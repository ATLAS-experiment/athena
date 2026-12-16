# Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration

from PyJobTransforms.TransformUtils import processPreExec, processPreInclude, processPostExec, processPostInclude
from RecJobTransforms.RecoSteering import RecoSteering

from AthenaCommon.Logging import logging
log = logging.getLogger('RAWtoDAOD_TLA')


def configureFlags(runArgs):
    # some basic settings here...
    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    flags = initConfigFlags()
    from PyJobTransforms.CommonRunArgsToFlags import commonRunArgsToFlags
    commonRunArgsToFlags(runArgs, flags)

    # Input
    if hasattr(runArgs, 'inputBSFile'):
        log.info("Enters the inputBSFile if")
        flags.Input.Files = runArgs.inputBSFile

    if hasattr(runArgs, 'inputRDOFile'):
        log.info("Enters the inputRDOFile if")
        flags.Input.Files = runArgs.inputRDOFile

    from TrigEDMConfig.DataScoutingInfo import getDataScoutingTypeFromStream, getDataScoutingStreams
    if flags.Input.TriggerStream in getDataScoutingStreams():
       dstype = getDataScoutingTypeFromStream(flags.Input.TriggerStream)


    # Output
    if hasattr(runArgs, 'outputDAOD_TLAFile'):
        flags.Output.AODFileName = runArgs.outputDAOD_TLAFile
        log.info("---------- Configured DAOD_TLA output")
        if not flags.Input.isMC:
            flags.Trigger.AODEDMSet=dstype
        from AthenaConfiguration.DetectorConfigFlags import allDetectors
        disabled_detectors = allDetectors
    elif hasattr(runArgs, 'outputDAOD_TLAFTAGPEBFile'):
        flags.Output.AODFileName = runArgs.outputDAOD_TLAFTAGPEBFile
        log.info("---------- Configured DAOD_TLAFTAGPEB output")
        if not flags.Input.isMC:
            flags.Trigger.AODEDMSet=dstype
        disabled_detectors = [
            'TRT',
            'LAr', 'Tile', 'MBTS',
            'CSC', 'MDT', 'RPC', 'TGC',
            'sTGC', 'MM',
            'Lucid', 'ZDC', 'ALFA', 'AFP',
        ]
    elif hasattr(runArgs, 'outputDAOD_TLADJETPEBFile'):
        flags.Output.AODFileName = runArgs.outputDAOD_TLADJETPEBFile
        log.info("---------- Configured DAOD_TLADJETPEB output")
        if not flags.Input.isMC:
            flags.Trigger.AODEDMSet=dstype
        disabled_detectors = [
            'MBTS',
            'Lucid', 'ZDC', 'ALFA', 'AFP',
        ]
    elif hasattr(runArgs, 'outputDAOD_TLAEGAMPEBFile'):
        flags.Output.AODFileName = runArgs.outputDAOD_TLAEGAMPEBFile
        log.info("---------- Configured DAOD_TLAEGAMPEB output")
        if not flags.Input.isMC:
            flags.Trigger.AODEDMSet=dstype
        disabled_detectors = [
            'MBTS',
            'CSC', 'MDT', 'RPC', 'TGC',
            'sTGC', 'MM',
            'Lucid', 'ZDC', 'ALFA', 'AFP',
        ]

    from RecJobTransforms.RecoConfigFlags import recoRunArgsToFlags
    recoRunArgsToFlags(runArgs, flags)

    # Set non-default flags 
    flags.Trigger.doLVL1=False
    flags.Trigger.DecisionMakerValidation.Execute = False
    flags.Trigger.doNavigationSlimming = False
    flags.Trigger.L1.doCalo=False
    flags.Trigger.L1.doCTP=False

    from AthenaConfiguration.Enums import ProductionStep
    flags.Common.ProductionStep=ProductionStep.Reconstruction

    from AthenaConfiguration.AutoConfigFlags import GetFileMD
    from AthenaConfiguration.TestDefaults import defaultGeometryTags
    if GetFileMD(flags.Input.Files)["GeoAtlas"] is None:
        flags.GeoModel.AtlasVersion = defaultGeometryTags.RUN3
    
    # Setup detector flags
    from AthenaConfiguration.DetectorConfigFlags import disableDetectors
    disableDetectors(
        flags, toggle_geometry=True,
        detectors=disabled_detectors,
    )

    # Print reco domain status
    from RecJobTransforms.RecoConfigFlags import printRecoFlags
    printRecoFlags(flags)

    # Setup perfmon flags from runargs
    from PerfMonComps.PerfMonConfigHelpers import setPerfmonFlagsFromRunArgs
    setPerfmonFlagsFromRunArgs(flags, runArgs)

    # process pre-include/exec
    processPreInclude(runArgs, flags)
    processPreExec(runArgs, flags)

    if flags.Input.isMC and "TLA" not in flags.Trigger.AODEDMSet:
        log.error("Need to specify EDM type explicitly for MC!")
        return

    # To respect --athenaopts 
    flags.fillFromArgs()

    # Lock flags
    flags.lock()

    return flags



def fromRunArgs(runArgs):

    log.info('****************** STARTING TLA RAW Decoding (RAWtoDAOD_TLA) *****************')

    log.info('**** Transformation run arguments')
    log.info(str(runArgs))

    import time
    timeStart = time.time()

    flags = configureFlags(runArgs)
    log.info("Configuring according to flag values listed below")
    flags.dump()

    cfg = RecoSteering(flags)

    # import the TLA decoding
    cfg.flagPerfmonDomain('Trigger')

    # add additional objects reconstructed in RAWtoDAOD step (i.e. not in trigger EDM)
    additional_output_items = {
        'PhysicsTLA': [],
        'FTagPEBTLA':
        [
            'xAOD::BTaggingContainer#BTagging_HLT_AntiKt4EMPFlowJets_subresjesgscIS_ftf_TLA',
            'xAOD::BTaggingAuxContainer#BTagging_HLT_AntiKt4EMPFlowJets_subresjesgscIS_ftf_TLAAux.',
        ],
        'DarkJetPEBTLA': [],
        'EgammaPEBTLA': [],
        'MuonDS': [],
    }[flags.Trigger.AODEDMSet]
    from TLARecoConfig.DAOD_TLA_OutputConfig import DAOD_TLA_OutputCfg
    cfg.merge( DAOD_TLA_OutputCfg(flags, additional_output_items) )

    if flags.Trigger.AODEDMSet == 'FTagPEBTLA':
        from TLARecoConfig.FTagPEBRecoConfig import FTagPEBJetTagConfig
        cfg.merge(FTagPEBJetTagConfig(flags))

    #For MC, set up seeded decoding + online CaloCellMaker
    ebType=flags.Trigger.AODEDMSet
    roiName='HLT_Roi_Selected_'+ebType
    if flags.Input.isMC:
        if flags.Detector.GeometryMDT:
            cfg.getEventAlgo('MdtRdoToMdtPrepData').DoSeededDecoding=True
            cfg.getEventAlgo('MdtRdoToMdtPrepData').RoIs=roiName
        if flags.Detector.GeometryRPC:
            cfg.getEventAlgo('RpcRdoToRpcPrepData').DoSeededDecoding=True
            cfg.getEventAlgo('RpcRdoToRpcPrepData').RoIs=roiName
        if flags.Detector.GeometryTGC:
            cfg.getEventAlgo('TgcRdoToTgcPrepData').DoSeededDecoding=True
            cfg.getEventAlgo('TgcRdoToTgcPrepData').RoIs=roiName
        if flags.Detector.GeometryMM:
            cfg.getEventAlgo('MM_RdoToMM_PrepData').DoSeededDecoding=True
            cfg.getEventAlgo('MM_RdoToMM_PrepData').RoIs=roiName
        if flags.Detector.GeometrysTGC:
            cfg.getEventAlgo('StgcRdoToStgcPrepData').DoSeededDecoding=True
            cfg.getEventAlgo('StgcRdoToStgcPrepData').RoIs=roiName

        from AthenaConfiguration.Enums import LHCPeriod
        if flags.GeoModel.Run >= LHCPeriod.Run4:
            if flags.Detector.GeometryITkStrip:
                cfg.getEventAlgo('ActsStripClusterizationAlg').RoIs=roiName
                from RegionSelector.RegSelToolConfig import regSelTool_ITkStrip_Cfg
                cfg.getEventAlgo('ActsStripClusterizationAlg').RegSelTool=cfg.popToolsAndMerge(regSelTool_ITkStrip_Cfg(flags))

            if flags.Detector.GeometryITkPixel:
                cfg.getEventAlgo('ActsPixelClusterizationAlg').RoIs=roiName
                from RegionSelector.RegSelToolConfig import regSelTool_ITkPixel_Cfg
                cfg.getEventAlgo('ActsPixelClusterizationAlg').RegSelTool=cfg.popToolsAndMerge(regSelTool_ITkPixel_Cfg(flags))


        else:
            if flags.Detector.GeometryPixel:
                cfg.getEventAlgo('InDetPixelClusterization').isRoI_Seeded=True
                cfg.getEventAlgo('InDetPixelClusterization').RoIs=roiName
                from RegionSelector.RegSelToolConfig import regSelTool_Pixel_Cfg
                cfg.getEventAlgo('InDetPixelClusterization').RegSelTool=cfg.popToolsAndMerge(regSelTool_Pixel_Cfg(flags))
            if flags.Detector.GeometrySCT:
                cfg.getEventAlgo('InDetSCT_Clusterization').isRoI_Seeded=True
                cfg.getEventAlgo('InDetSCT_Clusterization').RoIs=roiName
                from RegionSelector.RegSelToolConfig import regSelTool_SCT_Cfg
                cfg.getEventAlgo('InDetSCT_Clusterization').RegSelTool=cfg.popToolsAndMerge(regSelTool_SCT_Cfg(flags))
            if flags.Detector.GeometryTRT:
                cfg.getEventAlgo('InDetTRT_RIO_Maker').isRoI_Seeded=True
                cfg.getEventAlgo('InDetTRT_RIO_Maker').RoIs=roiName
                from RegionSelector.RegSelToolConfig import regSelTool_TRT_Cfg
                cfg.getEventAlgo('InDetTRT_RIO_Maker').RegSelTool=cfg.popToolsAndMerge(regSelTool_TRT_Cfg(flags))

        if flags.Detector.GeometryCalo:
            from TriggerJobOpts.TriggerTransBSConfig import triggerTransBSCfg_Calo
            cfg.merge(triggerTransBSCfg_Calo(flags))
            from TrigCaloRec.TrigCaloRecConfig import hltCaloCellMakerCfg
            cfg.merge(hltCaloCellMakerCfg(flags,name='RoICaloCellmaker', roisKey=roiName, CellsName='AllCalo'))
        else:
            #needed to read SCell container in RDO files (maybe could get away with a more minimal set of algorithms)
            from TrigT2CaloCommon.TrigCaloDataAccessConfig import trigCaloDataAccessSvcCfg
            cfg.merge(trigCaloDataAccessSvcCfg(flags))

    # setup Metadata writer
    from xAODMetaDataCnv.InfileMetaDataConfig import SetupMetaDataForStreamCfg
    cfg.merge(SetupMetaDataForStreamCfg(flags,'AOD'))

    # Write stream metadata into TagInfo
    from EventInfoMgt.TagInfoMgrConfig import TagInfoMgrCfg
    cfg.merge(TagInfoMgrCfg(flags,
                            tagValuePairs={
                                "triggerStreamOfFile": ""
                                if flags.Input.isMC
                                else flags.Input.TriggerStream}))

    # Post-include
    processPostInclude(runArgs, flags, cfg)

    # Post-exec
    processPostExec(runArgs, flags, cfg)

    from AthenaCommon.Constants import INFO
    if flags.Exec.OutputLevel <= INFO:
        cfg.printConfig()

    # Run the final accumulator
    sc = cfg.run()
    timeFinal = time.time()
    log.info("Run RAWtoDAOD_TLA_skeleton in %d seconds", timeFinal - timeStart)

    import sys
    sys.exit(sc.isFailure())
