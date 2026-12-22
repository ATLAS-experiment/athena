# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

# from AthenaConfiguration.Enums import Format


def configureGeometry(flags, cfg):
    if flags.Detector.GeometryBpipe:
        from BeamPipeGeoModel.BeamPipeGMConfig import BeamPipeGeometryCfg

        cfg.merge(BeamPipeGeometryCfg(flags))

    if flags.Detector.GeometryPixel:
        from PixelGeoModel.PixelGeoModelConfig import PixelReadoutGeometryCfg

        cfg.merge(PixelReadoutGeometryCfg(flags))

    if flags.Detector.GeometrySCT:
        from SCT_GeoModel.SCT_GeoModelConfig import SCT_ReadoutGeometryCfg

        cfg.merge(SCT_ReadoutGeometryCfg(flags))

    if flags.Detector.GeometryTRT:
        from TRT_GeoModel.TRT_GeoModelConfig import TRT_ReadoutGeometryCfg

        cfg.merge(TRT_ReadoutGeometryCfg(flags))

    if flags.Detector.GeometryITkPixel:
        from PixelGeoModelXml.ITkPixelGeoModelConfig import ITkPixelReadoutGeometryCfg

        cfg.merge(ITkPixelReadoutGeometryCfg(flags))

    if flags.Detector.GeometryITkStrip:
        from StripGeoModelXml.ITkStripGeoModelConfig import ITkStripReadoutGeometryCfg

        cfg.merge(ITkStripReadoutGeometryCfg(flags))

    if flags.Detector.GeometryHGTD:
        from HGTD_GeoModelXml.HGTD_GeoModelConfig import HGTD_ReadoutGeometryCfg

        cfg.merge(HGTD_ReadoutGeometryCfg(flags))

    if flags.Detector.GeometryLAr:
        from LArGeoAlgsNV.LArGMConfig import LArGMCfg

        cfg.merge(LArGMCfg(flags))

    if flags.Detector.GeometryTile:
        from TileGeoModel.TileGMConfig import TileGMCfg

        cfg.merge(TileGMCfg(flags))

    if flags.Detector.GeometryMuon:
        from MuonConfig.MuonGeometryConfig import MuonGeoModelCfg

        cfg.merge(MuonGeoModelCfg(flags))

    # Trigger the build of the InDetServMat geometry
    # if any ID subsystems have been enabled
    if flags.Detector.GeometryID:
        from InDetServMatGeoModel.InDetServMatGeoModelConfig import (
             InDetServiceMaterialCfg)
        cfg.merge(InDetServiceMaterialCfg(flags))

    # Tracking geometry is conditions data, including in geometry-only sessions
    # where no extrapolator is configured to request it implicitly.
    from TrackingGeometryCondAlg.AtlasTrackingGeometryCondAlgConfig import (
        TrackingGeometryCondAlgCfg)
    cfg.merge(TrackingGeometryCondAlgCfg(flags))



def getATLASVersion():
    import os

    if "AtlasVersion" in os.environ:
        return os.environ["AtlasVersion"]
    if "AtlasBaseVersion" in os.environ:
        return os.environ["AtlasBaseVersion"]
    return "Unknown"


def VP1AlgCfg(flags, name="VP1AlgCA", *, useLegacyAnalysisExtrapolation=False, **kwargs):
    # This is based on a few old-style configuation files:
    # JiveXML_RecEx_config.py
    # JiveXML_jobOptionBase.py
    result = ComponentAccumulator()

    kwargs.setdefault("AtlasRelease", getATLASVersion())
    if kwargs.get("EmptyInput", False):
        # Disable the default tool handle: the framework also retrieves tools
        # after initialize(), even when VP1 skips its explicit retrieval.
        kwargs.setdefault("ExtrapolatorTool", "")
        kwargs["AnalysisExtrapolationEngine"] = ""
    elif useLegacyAnalysisExtrapolation and "AnalysisExtrapolationEngine" not in kwargs:
        from TrkConfig.AtlasExtrapolationEngineConfig import AtlasExtrapolationEngineCfg
        engine = result.getPrimaryAndMerge(AtlasExtrapolationEngineCfg(flags))
        kwargs["AnalysisExtrapolationEngine"] = engine.getFullJobOptName()
    the_alg = CompFactory.VP1Alg(name="VP1EventDisplayAlg", **kwargs)
    result.addEventAlgo(the_alg, primary=True)
    return result


def VP1EventInfoCfg(flags):
    """Provide the xAOD EventInfo read by VP1 when opening legacy POOL files."""
    cfg = ComponentAccumulator()
    collections = flags.Input.TypedCollections
    if "xAOD::EventInfo#EventInfo" in collections:
        return cfg

    legacy_keys = set()
    for item in collections:
        type_name, _, key = item.partition("#")
        if type_name in ("EventInfo", "PileUpEventInfo") and key:
            legacy_keys.add(key)
    # Keep the historical MC key and recognize both legacy data keys.
    for key in ("McEventInfo", "EventInfo", "ByteStreamEventInfo"):
        if key in legacy_keys:
            break
    else:
        if len(legacy_keys) != 1:
            return cfg
        key, = legacy_keys

    from xAODEventInfoCnv.xAODEventInfoCnvConfig import EventInfoCnvAlgCfg
    cfg.merge(EventInfoCnvAlgCfg(flags, inputKey=key))
    return cfg


def MuonRdoToDigitCfg(flags):
    """Decode only muon RDO containers present in the input metadata.

    Keep existing digits rather than scheduling a second writer for their keys.
    Missing detector inputs must not prevent displaying the other collections.
    """
    from AthenaCommon.Logging import logging

    log = logging.getLogger("VP1")
    cfg = ComponentAccumulator()
    collections = set(flags.Input.TypedCollections)
    prefix = flags.Overlay.BkgPrefix if flags.Common.isOverlay else ""
    conversions = (
        ("MDT", "MdtCsmContainer", "MDTCSM", "MdtDigitContainer", "MDT_DIGITS",
         "MdtRdoToMdtDigitCfg"),
        ("MM", "Muon::MM_RawDataContainer", "MMRDO", "MmDigitContainer", "MM_DIGITS",
         "MM_RdoToDigitCfg"),
        ("sTGC", "Muon::STGC_RawDataContainer", "sTGCRDO", "sTgcDigitContainer", "sTGC_DIGITS",
         "STGC_RdoToDigitCfg"),
        ("TGC", "TgcRdoContainer", "TGCRDO", "TgcDigitContainer", "TGC_DIGITS",
         "TgcRdoToTgcDigitCfg"),
        ("RPC", "RpcPadContainer", "RPCPAD", "RpcDigitContainer", "RPC_DIGITS",
         "RpcRdoToRpcDigitCfg"),
    )
    for detector, rdo_type, rdo_key, digit_type, digit_key, converter in conversions:
        rdo = f"{rdo_type}#{prefix}{rdo_key}"
        digits = f"{digit_type}#{prefix}{digit_key}"
        if digits in collections:
            log.info("Using existing %s digits from %s; RDO conversion is unnecessary",
                     detector, prefix + digit_key)
            continue
        nrpc_rdo = f"xAOD::NRPCRDOContainer#{prefix}NRPCRDO"
        has_nrpc = detector == "RPC" and nrpc_rdo in collections
        if rdo not in collections and not has_nrpc:
            log.debug("Input has no %s; skipping %s RDO-to-digit conversion. "
                        "Other VP1 collections remain available.", rdo, detector)
            continue

        from MuonConfig import MuonByteStreamCnvTestConfig

        kwargs = {}
        if detector == "RPC":
            # Select inputs explicitly: do not infer legacy presence from isMC
            # or the number of xAOD data/auxiliary metadata entries.
            kwargs.update(DecodeLegacyRDO=rdo in collections, DecodeNrpcRDO=has_nrpc)
        cfg.merge(getattr(MuonByteStreamCnvTestConfig, converter)(flags, **kwargs))
        inputs = [prefix + rdo_key] if rdo in collections else []
        if has_nrpc:
            inputs.append(prefix + "NRPCRDO")
        log.info("Configured %s RDO-to-digit conversion from %s", detector, ", ".join(inputs))
    return cfg


def SetupVP1():
    import os

    from AthenaConfiguration.Enums import Format
    from AthenaCommon.Logging import logging
    from AthenaCommon.Constants import VERBOSE

    # ++++ Firstly we setup flags ++++
    _logger = logging.getLogger("VP1")
    _logger.setLevel(VERBOSE)

    from AthenaConfiguration.AllConfigFlags import initConfigFlags

    flags = initConfigFlags()
    flags.addFlag("VP1.UseLegacyAnalysisExtrapolation", False)
    flags.Concurrency.NumThreads = 0
    # ^ VP1 will not work with the scheduler, since its condition/data dependencies are not known in advance
    # More in details: the scheduler needs to know BEFORE the event, what the dependencies of each Alg are.
    # So for VP1, no dependencies are declared, which means the conditions data is not there.
    # So when I load tracks, the geometry is missing and it crashes.
    # Turning off the scheduler (with NumThreads=0) fixes this.

    parser = flags.getArgumentParser()
    parser.prog = "vp1"
    parser.allow_abbrev = False  # Match early bootstrap parsing before preloading libraries.
    parser.allow_abbrev = False
    parser.description = """
    VP1, or Virtual Point 1, is the interactive 3D event display for the ATLAS experiment at CERN.
    Detailed documentation can be found at the webpage: https://atlas-vp1.web.cern.ch/atlas-vp1
    but below are the flags that can be used to configure VP1 (most are standard Athena flags, but some are VP1-specific).
    """
    parser.description = """
    So for example, to run VP1 on a file: vp1 [options] myESD.pool.root"""
    # Add VP1-specific arguments here, but remember you can also directly pass flags in form <flagName>=<value>.
    group = parser.add_argument_group("VP1 specific")
    from VP1Algs.VP1RemoteMode import addRemoteArguments
    addRemoteArguments(group)
    group.add_argument(
        "--easy", action="store_true", help="Use the simplified preset and filter track collections by geometry."
    )
    group.add_argument(
        "Filename",
        nargs='?',
        help="Input file to pass to VP1 (i.e. vp1 myESD.pool.root as an alternative to vp1 --filesInput=[])",
        metavar="File name",
    )
    group.add_argument(
        "--config",
        nargs="*",
        help="Config file to use for VP1. If not specified, the default configuration will be used.",
    )
    group.add_argument(
        "--verboseAthena",
        action="store_true",
        help="If false, tell Athena to suppress INFO messages and below.",
    )
    group.add_argument(
        "--online", action="store_true", help="Use this flag for running VP1 at P1."
    )
    group.add_argument(
        "--cruise",
        type=int,
        help="Start in cruise mode, changing events after N seconds.",
    )
    # Phase-II
    group.add_argument(
        "--phaseII", action="store_true", help="Launch VP1 with the current default Run4 geometry tag for Phase-II [that is, it sets 'flags.GeoModel.AtlasVersion = defaultGeometryTags.RUN4']. It cannot be used when running VP1 on a data file, otherwise it interferes with the auto-configuration from the metadata stored in the file."
    )
    # JSON server
    group.add_argument(
        "--server",
        action="store_true",
        help="Run VP1 without showing its GUI and wait for JSON WebSocket clients.",
    )
    group.add_argument(
        "--server-port",
        type=int,
        metavar="PORT",
        help="Loopback WebSocket port used with --server (default: 8765).",
    )
    group.add_argument(
        "--server-plugin",
        metavar="NAME",
        help="VP1 plugin or channel to load in server mode (default: 3DCocktail).",
    )
    group.add_argument(
        "--server-list-plugins",
        action="store_true",
        help="List VP1 plugins discoverable by server mode and exit.",
    )
    # Batch
    group.add_argument(
        "--batch",
        action="store_true",
        help="Run VP1 in 'batch' mode with a given configuration file.",
    )
    group.add_argument(
        "--batch-all-events",
        action="store_true",
        help="Process all events in the input data file in '-batch' mode. Use this together with '-batch'.",
    )
    group.add_argument(
        "--batch-n-events",
        type=int,
        help="Process 'N' events in the input data file in '-batch' mode. Use this together with '-batch'.",
    )
    group.add_argument(
        "--batch-output-folder",
        help="Specify an output folder to store the event displays produced with the '-batch' option.",
    )
    group.add_argument(
        "--batch-random-config",
        action="store_true",
        help="Run VP1 in 'batch' mode; for each single event a configuration file will be randomly picked out of the configuration files provided by the user. Use this together with '-batch'.",
    )
    # Live / Livelocal
    group.add_argument(
        "--live", action="store_true", help="Run on live events from point 1."
    )
    group.add_argument(
        "--livelocal",
        action="store_true",
        help="Run on live events from point 1 in local directory.",
    )
    group.add_argument(
        "--eventsrc",
        help="Directory to take single event files from (do not specify input files in this case). To get files from a web server (i.e. live events), put instead the url to the file residing in the same directory (most users should just use the --live option instead).",
    )
    group.add_argument(
        "--extraevtsrcdir",
        help="Directory to take single event files from (do not specify input files in this case). To get files from a web server (i.e. live events), put instead the url to the file residing in the same directory (most users should just use the -live option instead).",
    )
    group.add_argument(
        "--eventcpy",
        help="Directory to keep local copies of processed event files. If --eventsrc is set, then -eventcpy will default to /tmp/emoyse/vp1events/6897 .",
    )
    # group.add_argument('--nocleanupeventcpy', action='store_true', help="Prevent removal of eventcpy directory after athena process finishes.")
    # Commented, because I'm not sure how to implement this safely, yet -- TODO.

    args = flags.fillFromArgs(parser=parser)

    if args.help:
        print(args)
        # No point doing more here, since we just want to print the help.
        import sys
        sys.exit()

    if args.server_list_plugins:
        print_server_plugins()
        return

    if args.server and args.batch:
        parser.error("--server and --batch cannot be used together")
    if args.server_plugin is not None and not args.server:
        parser.error("--server-plugin can only be used together with --server")
    if args.server_port is not None and not args.server:
        parser.error("--server-port can only be used together with --server")
    if args.server_port is not None and not 1 <= args.server_port <= 65535:
        parser.error("--server-port must be between 1 and 65535")

    if args.easy:
        os.environ["VP1_ALWAYS_SHOW_ALL_TRACK_COLLECTIONS"] = "0"
    else:
        os.environ.setdefault("VP1_ALWAYS_SHOW_ALL_TRACK_COLLECTIONS", "1")

    from VP1Algs.VP1RemoteMode import configureRemoteMode
    configureRemoteMode(no_remote=args.no_remote, force_remote=args.remote, reuse_bootstrap=True)

    # Support the positional version of passing file name e.g. vp1 myESD.pool.root
    if args.Filename and (
        flags.Input.Files == []
        or flags.Input.Files == ["_ATHENA_GENERIC_INPUTFILE_NAME_"]
    ):
        flags.Input.Files = [args.Filename]

    _logger.verbose("+ About to set flags related to the input")


    # This dict stores the variables to set the VP1Alg properties
    vp1config = {}


    # Empty input is not normal for Athena, so we will need to check
    # this repeatedly below
    vp1_empty_input = False
    # This covers the use case where we launch VP1
    # without input files; e.g., to check the detector description
    if (flags.Input.Files == [] or flags.Input.Files == ["_ATHENA_GENERIC_INPUTFILE_NAME_"]):
      if not args.phaseII:
        from Campaigns.Utils import Campaign
        from AthenaConfiguration.TestDefaults import defaultGeometryTags

        vp1_empty_input = True

        # NB Must set e.g. ConfigFlags.Input.Runparse_args() Number and
        # ConfigFlags.Input.TimeStamp before calling the
        # MainServicesCfg to avoid it attempting auto-configuration
        # from an input file, which is empty in this use case.
        # If you don't have it, it (and/or other Cfg routines) complains and crashes.
        # See also:
        # https://acode-browser1.usatlas.bnl.gov/lxr/source/athena/InnerDetector/InDetConditions/SCT_ConditionsAlgorithms/python/SCT_DCSConditionsTestAlgConfig.py#0023
        flags.Input.ProjectName = "mc20_13TeV"
        flags.Input.RunNumbers = [330000]
        flags.Input.TimeStamps = [1]
        flags.Input.TypedCollections = []

        # set default CondDB and Geometry version
        flags.IOVDb.GlobalTag = "OFLCOND-MC23-SDR-RUN3-02"
        flags.Input.isMC = True
        flags.Input.MCCampaign = Campaign.Unknown
        flags.GeoModel.AtlasVersion = defaultGeometryTags.RUN3
      elif args.phaseII:
        _logger.verbose("Phase-II mode!")
        from Campaigns.Utils import Campaign
        from AthenaConfiguration.TestDefaults import defaultConditionsTags, defaultGeometryTags
        vp1_empty_input = True
        flags.Input.ProjectName = "mc21_14TeV"
        flags.Input.RunNumbers = [601229]
        flags.Input.TimeStamps = [1]
        flags.Input.TypedCollections = []

        # set default CondDB and Geometry version
        flags.IOVDb.GlobalTag = defaultConditionsTags.RUN4_MC
        flags.Input.isMC = True
        flags.Input.MCCampaign = Campaign.Unknown
        flags.GeoModel.AtlasVersion = defaultGeometryTags.RUN4
        
        
    # Here we consider the use case where we launch VP1 
    # with input data files 
    # (such as ESD, HITS, RDO, or any other pool.root file)
    else:

        if args.phaseII:
            _logger.error("VP1: The use of the `--phaseII` flag with input data file is not supported. When you run VP1 on input data file, metadata are taken from the data file itself. Please remove `--phaseII` and relaunch. However, if needed, you can still steer Athena by using the standard Athena flags and options. Exiting...\n")
            import sys
            sys.exit(2)

        # Check local files here. Athena resolves XRootD URLs when reading input.
        from os import path

        for file in flags.Input.Files:
            if not file.startswith("root://") and not path.exists(file):
                _logger.warning("Input file '%s' does not exist", file)
                import sys
                sys.exit(1)
    
    vp1config.setdefault("EmptyInput", vp1_empty_input)

    # Set the online flag if we are running at P1
    if args.online:
        flags.Common.isOnline = args.online
    elif "HLTP" in flags.IOVDb.GlobalTag:
        print(
            "HLTP detected in the global tag, but --online mode is not enabled. Enabling it now."
        )
        flags.Common.isOnline = True
    
    _logger.verbose("+ ... Input flags done")

    _logger.verbose("+ About to set the detector flags")
    # So we can now set up the geometry flags from the input
    from AthenaConfiguration.DetectorConfigFlags import setupDetectorFlags

    setupDetectorFlags(
        flags,
        None,
        use_metadata=not vp1_empty_input,
        toggle_geometry=True,
        keep_beampipe=True,
    )
    _logger.verbose("+ ... Detector flags done")

    # finalize setting flags: lock them.
    flags.lock()

    # DEBUG -- inspect the flags
    flags.dump()
    # flags._loadDynaFlags('GeoModel') # for debug
    # flags._loadDynaFlags('Detector') # for debug
    # flags.dump('Detector.(Geometry|Enable)', True) # for debug

    # ++++ Now we setup the actual configuration ++++

    # NB Must have set ConfigFlags.Input.RunNumber and
    # ConfigFlags.Input.TimeStamp before calling to avoid
    # attempted auto-configuration from an input file.
    _logger.verbose("+ Setup main services, and input file reading")

    from AthenaConfiguration.MainServicesConfig import MainServicesCfg

    cfg = MainServicesCfg(flags)

    if not vp1_empty_input:
        # Only do this if we have input files, otherwise flags will try to read metadata
        # Check if we are reading from POOL and setupo convertors if so
        if flags.Input.Format is Format.POOL:
            from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg

            cfg.merge(PoolReadCfg(flags))
            cfg.merge(VP1EventInfoCfg(flags))

            from TrkConfig.TrackCollectionReadConfig import TrackCollectionReadCfg
            cfg.merge(TrackCollectionReadCfg(flags, "Tracks"))


            from TrkConfig.AtlasExtrapolatorConfig import AtlasExtrapolatorCfg
            toolAtlasExtrapolator = cfg.popToolsAndMerge(AtlasExtrapolatorCfg(flags))
            cfg.addPublicTool(toolAtlasExtrapolator)
            vp1config.setdefault("ExtrapolatorTool", toolAtlasExtrapolator.getFullJobOptName())


            from TrkEventCnvTools.TrkEventCnvToolsConfig import TrkEventCnvSuperToolCfg
            cfg.merge(TrkEventCnvSuperToolCfg(flags))


        if flags.Input.isMC and "xAOD::TruthEventContainer#TruthEvents" not in flags.Input.TypedCollections:
            # AOD2xAOD Truth conversion
            from xAODTruthCnv.xAODTruthCnvConfig import GEN_AOD2xAODCfg
            cfg.merge(GEN_AOD2xAODCfg(flags))

    _logger.verbose("+ ... Main services done")

    _logger.verbose("+ About to setup geometry")
    configureGeometry(flags, cfg)
    _logger.verbose("+ ... Geometry done")

    # Setup some VP1 specific stuff
    if not args.verboseAthena:
        # Suppress the output from Athena
        _logger.warning("From here, we are suppressing most messages from Athena.")
        _logger.info("To see more, use the --verboseAthena flag; e.g., 'vp1 myESD.root --verboseAthena'")
        msgService = cfg.getService("MessageSvc")
        msgService.OutputLevel = 4

    if args.cruise:
        vp1config.setdefault("InitialCruiseMode", "EVENT")
        vp1config.setdefault("InitialCruiseModePeriod", args.cruise)

    if args.config:
        print("Using config file", args.config)
        vp1config.setdefault("InitialInputVP1Files", args.config)

    # JSON server and batch modes
    if args.server:
        setup_server_mode(args)

    if args.batch:
        setup_batch_mode(args)

    # Event copying and live
    if args.eventsrc:
        vp1config.setdefault("MultipleFilesON", True)

    if args.live or args.livelocal:
        setup_live_mode(args, vp1config)

    cfg.merge(MuonRdoToDigitCfg(flags))

    # configure VP1
    cfg.merge(VP1AlgCfg(
        flags, useLegacyAnalysisExtrapolation=flags.VP1.UseLegacyAnalysisExtrapolation, **vp1config
    ))
    cfg.run()


def setup_live_mode(args, vp1config):
    vp1config.setdefault("MultipleFilesON", True)
    if args.eventcpy:
        vp1config.setdefault("vp1Alg.MFLocalCopyDir", args.eventcpy)
    if args.extraevtsrcdir:
        vp1config.setdefault("MFAvailableLocalInputDirectories", args.extraevtsrcdir)
    if args.live:
        vp1config.setdefault(
            "MFSourceDir",
            "https://atlas-live.cern.ch/event_files/L1MinBias/vp1fileinfo.txt",
        )
    elif args.livelocal:
        vp1config.setdefault("MFSourceDir", "/VP1_events/")


def setup_batch_mode(args):
    # BATCH-MODE
    # If "--batch" is True, then set the corresponding env var.
    # The GUI of VP1 will not be shown, but the config file will be taken
    # and in the end a render of the 3D window will be saved as PNG file.
    import os

    if args.batch:
        os.putenv("VP1_BATCHMODE", "1")
    if args.batch_all_events:
        os.putenv("VP1_BATCHMODE_ALLEVENTS", "1")
    if args.batch_n_events:
        os.putenv("VP1_BATCHMODE_NEVENTS", str(args.batch_n_events))
    if args.batch_output_folder:
        os.putenv("VP1_BATCHMODE_OUT_FOLDER", args.batch_output_folder)
    if args.batch_random_config:
        os.putenv("VP1_BATCHMODE_RANDOMCONFIG", "1")


def setup_server_mode(args):
    """Configure a hidden VP1 session controlled through WebSocket JSON."""
    import os

    os.environ["VP1_SERVERMODE"] = "1"
    os.environ["VP1_JSON_WEBSOCKET"] = "1"
    os.environ["VP1_JSON_WEBSOCKET_PORT"] = str(args.server_port or 8765)
    os.environ["VP1_SERVER_PLUGIN"] = args.server_plugin or "3DCocktail"


def print_server_plugins():
    """Print VP1 plugin libraries found through the normal search paths."""
    import os
    import sys
    from pathlib import Path

    suffix = ".dylib" if sys.platform == "darwin" else ".so"
    directories = []
    directories.extend(filter(None, os.environ.get("VP1PLUGINPATH", "").split(":")))
    directories.extend(
        str(Path(path) / "vp1plugins")
        for path in filter(None, os.environ.get("LD_LIBRARY_PATH", "").split(":"))
    )
    directories.append(os.getcwd())

    plugins = {}
    for directory in directories:
        plugin_directory = Path(directory)
        if not plugin_directory.is_dir():
            continue
        # VP1 channel plugins follow the libVP1*Plugin naming convention.
        # Do not list every Athena shared library when VP1PLUGINPATH points at
        # a general InstallArea/lib directory.
        for plugin in sorted(plugin_directory.glob(f"libVP1*Plugin{suffix}")):
            plugins.setdefault(plugin.name, plugin.resolve())

    if not plugins:
        print("No VP1 plugins were found in VP1PLUGINPATH or LD_LIBRARY_PATH.")
        return

    print("Available VP1 server plugins:\n\n")
    for filename, path in plugins.items():
        name = filename.removesuffix(suffix).removeprefix("lib")
        if name.startswith("VP1"):
            name = name[3:]
        name = name.removesuffix("Plugin")
        print(f"  {name:<24} {path}")
    print(
        "\n---\n\n"
        "Use a name from the first column with --server-plugin; for example, "
        "'vp1 --server --server-plugin 3DCocktail FILE' or "
        "'vp1 --server --server-plugin Geometry FILE'."
    )


if __name__ == "__main__":
    # Run with e.g. 
    # python -m VP1Algs.VP1AlgConfig --filesInput=myESD_ca.pool.root
    SetupVP1()
    import sys

    sys.exit()
