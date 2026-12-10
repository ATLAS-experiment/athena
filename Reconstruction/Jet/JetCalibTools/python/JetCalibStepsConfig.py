# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
## *********************************************
from AnaAlgorithm.DualUseConfig import isAthena
if not isAthena:
    ## If in AnalysisBase and not in Athena, import JetAnalysisCommon
    ## which will set-up replacement for some Athena modules and allow standard jet config to be invoked.
    ## IMPORTANT:  1st import (and define) AlgSequence
    import AnaAlgorithm.AlgSequence # noqa: F401
    import JetRecConfig.JetAnalysisCommon # noqa: F401
## *********************************************
from AthenaCommon import Logging
jcslog = Logging.logging.getLogger('JetCalibStepsConfig')

from JetToolHelpers.HelperConfig import VarToolCfg, HistoInputCfg
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.AutoConfigFlags import GetFileMD
from AthenaConfiguration.Enums import LHCPeriod
from PathResolver import PathResolver
import json

def histoReaderCfg(flags, Tname, histoParams):
    """
    Histogram reader (JetToolHelpers HistoInput tool) from a YAML reader block.
    The block holds the HistoInputCfg arguments; its inputFile is resolved with PathResolver.
    """
    if 'inputFile' not in histoParams:
        raise JetCalibConfigError(f'Histogram reader {Tname}: inputFile missing in its YAML block')
    histoParams = dict(histoParams, inputFile=PathResolver.FindCalibFile(histoParams['inputFile']))
    return HistoInputCfg(flags, Tname=Tname, **histoParams)

def configureSmearingCalibStep(flags, **configDict):
    """
    Smear step: smears the jets in MC so that their resolution matches the one in data.
    """

    configDict.setdefault('OutScale', 'JetSmearedMomentum')

    # Both histogram readers are configured explicitly. Settings they share can be written once
    # in the YAML file with an anchor, e.g. HistoReaderMC: &smear {...} and HistoReaderData: {<<: *smear, histName: ...}
    if "HistoReader" in configDict:
        raise JetCalibConfigError("Smear: the HistoReader shorthand block is not supported anymore, "
                                  "please use HistoReaderMC and HistoReaderData (a YAML anchor can share common settings)")

    # Each YAML block configures the histogram reader of the same name
    configDict["HistoReaderMC"] = histoReaderCfg(flags, "HistToolMC", configDict["HistoReaderMC"])
    configDict["HistoReaderData"] = histoReaderCfg(flags, "HistToolData", configDict["HistoReaderData"])

    step = CompFactory.SmearingCalibStep("SmearingCalibStep", **configDict)

    return [step]

def configurePileup1DResidualCalibStep(flags, **configDict):
    """
    Residual step: rho * area subtraction and 1D residual pileup correction with parameters given in the YAML.
    """
    configDict.setdefault('OutScale', 'JetPileupScaleMomentum')
    configDict.setdefault('IsData', not flags.Input.isMC)
    step = CompFactory.Pileup1DResidualCalibStep("Pileup1DResidualCalibStep", **configDict)
    return [step]

def configurePileupCalibStep(flags, **configDict):
    """
    Pileup step: rho * area subtraction and histogram based residual pileup correction in mu and NPV.
    """
    configDict.setdefault('OutScale', 'JetPileupScaleMomentum')
    configDict.setdefault('IsData', not flags.Input.isMC)

    # Each YAML block configures the histogram reader of the same name
    histoParamsMu = configDict.pop('HistoReaderMu', None)
    histoParamsNPV = configDict.pop('HistoReaderNPV', None)

    # The residual histograms are only needed if the residual correction is applied
    # (DoResidual defaults to True in PileupCalibStep)
    if configDict.get('DoResidual', True):
        if histoParamsMu is None or histoParamsNPV is None:
            raise JetCalibConfigError('Pileup: the residual correction needs HistoReaderMu and HistoReaderNPV in the YAML config')
        configDict["HistoReaderMu"] = histoReaderCfg(flags, "HistToolMu", histoParamsMu)
        configDict["HistoReaderNPV"] = histoReaderCfg(flags, "HistToolNPV", histoParamsNPV)

    step = CompFactory.PileupCalibStep("PileupCalibStep", **configDict)
    return [step]

def configureGSCCalibStep(flags, **configDict):
    """
    GSC step: global sequential calibration in charged fraction, EM3, Tile0, nTrk, track width
    and (optionally) punch through, with one histogram reader per eta bin.
    """

    configDict.setdefault('OutScale', 'JetGSCScaleMomentum')

    # Default file for all GSC histogram readers; a reader block can set its own inputFile
    defaultFileGSC = configDict.pop('CalibFile')

    def defaultGSCHistReaders(varX, varY, histTerm, nEtaBins):
        """ One HistoInput2D configuration per eta bin, read from the default GSC file """
        return [dict(varX=varX, varY=varY,
                     histName=f"AntiKt4EMPFlow_{histTerm}_interpolation_resp_eta_{j}",
                     inputFile=defaultFileGSC)
                for j in range(nEtaBins)]

    nTrkVar = dict(Name="nTrk", Type="int")
    nSegmentsVar = dict(Name="Nsegments", Type="int")

    # These HistoInput2D defaults can't be set in the C++, so are set here
    defaultHistTools = dict(
        HistoReaderEM3             = defaultGSCHistReaders("pt", "EM3",             "EM3",             35),
        HistoReaderChargedFraction = defaultGSCHistReaders("pt", "ChargedFraction", "chargedFraction", 25),
        HistoReaderTile0           = defaultGSCHistReaders("pt", "Tile0",           "Tile0",           18),
        HistoReaderNTrk            = defaultGSCHistReaders("pt", nTrkVar,           "nTrk",            25),
        HistoReaderTrackWidth      = defaultGSCHistReaders("pt", "trackWIDTH",      "trackWIDTH",      25),
        HistoReaderPunchThrough    = defaultGSCHistReaders("e",  nSegmentsVar,      "PunchThrough",    2),
    )

    # (Apply switch, HistoReader property, default of the switch), as in GSCCalibStep
    gscTerms = [
        ('ApplyChargedFraction', 'HistoReaderChargedFraction', True),
        ('ApplyEM3',             'HistoReaderEM3',             True),
        ('ApplyTile0',           'HistoReaderTile0',           True),
        ('ApplyNTrk',            'HistoReaderNTrk',            True),
        ('ApplyTrackWidth',      'HistoReaderTrackWidth',      True),
        ('ApplyPunchThrough',    'HistoReaderPunchThrough',    False),
    ]
    gscSteps = [reader for switch, reader, default in gscTerms if configDict.get(switch, default)]

    # Build the hist tools
    for key in gscSteps:
        # Use defaultHistTools by default
        if key not in configDict:
            toolArray = defaultHistTools[key]

        # In this case the full list of sub-tools has been specified in the YAML
        # and the defaultDict will be fully overwritten (ie. all parameters must be specified)
        elif isinstance(configDict[key],list):
            toolArray = configDict[key]
            for subDict in toolArray:
                subDict.setdefault('inputFile',defaultFileGSC)

        # Functionality to build the arrays of histogram reader from a shorter block in the YAML file
        # Fall back on defaultHistTools for defaults
        else:
            baseDict = dict(configDict[key])
            nHist = baseDict.pop('nHist')
            histNameBase = baseDict.pop('histNameBase')
            inputFile = baseDict.pop('inputFile', defaultFileGSC)
            varX = baseDict.pop('varX',defaultHistTools[key][0]['varX'])
            varY = baseDict.pop('varY', defaultHistTools[key][0]['varY'])
            toolArray = [dict(varX = varX, varY = varY, histName=f'{histNameBase}_{j}', inputFile = inputFile) for j in range(nHist)]

        # Convert array of properties to HistoInput tools
        configDict[key] = [histoReaderCfg(flags, f"HistTool{key.removeprefix('HistoReader')}Bin{j}", toolConfig) for j, toolConfig in enumerate(toolArray)]

    step = CompFactory.GSCCalibStep("GSCCalibStep", **configDict)

    return [step]

def configureEtaJESCalibStep(flags, **configDict):
    """
    EtaJES step: MC based energy and eta calibration from text file constants or splines.
    """
    configDict.setdefault('OutScale', 'JetEtaJESScaleMomentum')
    pVars = configDict.pop("ParametrizedVars")

    step = CompFactory.EtaJESCalibStep("EtaJESCalibStep",
                                       VarToolE=VarToolCfg(flags, Tname="VarToolEtaJES", var=pVars['VarE']),
                                       VarToolEta=VarToolCfg(flags, Tname="VarToolEtaJES", var=pVars["VarEta"]),
                                       **configDict
                                       )
    return [step]

def configureJMSCalibStep(flags, **configDict):
    """
    JMS step: MC based jet mass scale calibration from a 3D histogram.
    """

    configDict.setdefault('OutScale', 'JetJMSScaleMomentum')
    histoParams = configDict["HistoReaderJMS"]

    configDict["HistoReaderJMS"] = histoReaderCfg(flags, "HistToolJMS", histoParams)
    configDict['VarToolX'] = VarToolCfg(flags, var=histoParams['varX'], Tname="VarToolJMS")
    configDict['VarToolZ'] = VarToolCfg(flags, var=histoParams['varZ'], Tname="VarToolJMS")

    step = CompFactory.JMSCalibStep("JMSCalibStep",
                                    **configDict
                                    )
    return [step]

def configureInSituCalibStep(flags, **configDict):
    """
    InSitu step: time dependent in situ calibration (relative eta intercalibration and absolute scale),
    applied to data, or to MC if CalibrateMC is set. Optionally followed by the in situ JMS calibration.
    """
    configDict.setdefault('OutScale', 'JetInsituScaleMomentum')
    # Each YAML block configures the histogram reader of the same name
    histoParamsEtaInter = configDict.pop('HistoReaderEtaInter')
    histoParamsAbs = configDict.pop('HistoReaderAbs')

    # Optional in situ JMS step, configured by the HistoReaderAbsJMS block
    histoParamsAbsJMS = configDict.pop('HistoReaderAbsJMS', None)

    # One file per run period, shared by the EtaInter and Abs readers
    if 'inputFile' in histoParamsEtaInter or 'inputFile' in histoParamsAbs:
        raise JetCalibConfigError('InSitu: the files of HistoReaderEtaInter and HistoReaderAbs are set with CalibFiles (one per period)')
    calibFiles = configDict.pop('CalibFiles')
    configDict['HistoReaderEtaInter'] = [histoReaderCfg(flags, f"HistToolEtaInterPeriod{j}", dict(histoParamsEtaInter, inputFile=calibFile))
                                         for j, calibFile in enumerate(calibFiles)]
    configDict['HistoReaderAbs'] = [histoReaderCfg(flags, f"HistToolAbsPeriod{j}", dict(histoParamsAbs, inputFile=calibFile))
                                    for j, calibFile in enumerate(calibFiles)]

    configDict['IsMC'] = flags.Input.isMC

    steps = [CompFactory.InSituCalibStep("InSituCalibStep", **configDict)]

    # JMS
    if histoParamsAbsJMS:
        steps.append(
            CompFactory.InSituJMSCalibStep("InSituJMSCalibStep",
                                           CalibrateMC = configDict.get("CalibrateMC",False),
                                           IsMC = flags.Input.isMC,
                                           # modifying insitu scale rather than defining a new scale
                                           InScale = "JetInsituScaleMomentum",
                                           OutScale = "JetInsituScaleMomentum",
                                           HistoReaderAbsJMS = histoReaderCfg(flags, "HistToolAbsJMS", histoParamsAbsJMS),
                                           ))

    return steps

def configureAF3Step(flags, **configDict):
    """
    AF3 step: residual correction for AF3 fast simulation.
    """
    configDict.setdefault('OutScale','JetFastSimScaleMomentum')
    # Get the settings for the histograms:
    configDict["HistoReader"] = histoReaderCfg(flags, "HistToolAF3", configDict["HistoReader"])

    return [CompFactory.Generic4VecCorrectionStep("AF3CalibStep", **configDict)]

def configurePtResidualStep(flags, **configDict):
    """
    PtResidual step: residual pT correction after the GSC.
    """
    configDict.setdefault('OutScale','JetPtResidualScaleMomentum')
    # Get the settings for the histograms:
    histoParams = dict(configDict["HistoReader"])

    # Define the VarTool used to switch to bin centers
    if configDict.get('UseBinCenter', False):
        varBinCenter = histoParams.pop('varBinCenter')
        configDict['VarToolBinCenter'] = VarToolCfg(flags, var=varBinCenter, Tname="VarToolForBinCenter")

    # 2D histogram with correction factors
    configDict["HistoReader"] = histoReaderCfg(flags, "HistToolPtResidual", histoParams)

    return [CompFactory.Generic4VecCorrectionStep("PtResidualCalibStep", **configDict)]

def configureMC2MCStep(flags, **configDict):
    """
    MC2MC step: correction for the parton shower and hadronisation model of the sample, per jet flavour.
    The file is chosen from the generator of the input sample. Not run for Pythia samples.
    """
    configDict.setdefault('OutScale','JetMC2MCScaleMomentum')
    # Generator and version are the first item
    for key, value in flags.Input.GeneratorsInfo.items():
        generator = key
        generatorVersion = value
        break

    # Get the shower model:
    showerModel = ''
    # Check first if the DSID is on the exceptions list
    mcDSID = flags.Input.MCChannelNumber
    with open(PathResolver.FindCalibFile("JetCalibTools/MC2MC_exceptions_DSID.json")) as jsonFile:
        data = json.load(jsonFile)
        for key, value in data.items():
            if key == mcDSID:
                showerModel = value

    if showerModel == '':
        genType, psType, hadType = generatorDict[generator]
        version = generatorVersion.replace('.','')[:3]
        if (generator == 'Pythia8' or generator == 'Pythia8B') and not version.startswith('8'):
            version = '8'+version
        showerModel = genType+"-"+version+"-"+psType+"-"+hadType

        with open(PathResolver.FindCalibFile("JetCalibTools/MC2MC_showerRemap.json")) as jsonFile:
            data = json.load(jsonFile)
            foundMatch = False
            for key, value in data.items():
                if key == showerModel:
                    showerModel = value
                    foundMatch = True
                    break
            if not foundMatch:
                for key, value in data.items():
                    if key == genType+"-"+version:
                        showerModel = value+"-"+psType+"-"+hadType
                        break

    jcslog.info(f'Using shower model {showerModel} for the MC-to-MC correction')

    # Get the settings for the histograms:
    # The file name is built from CalibFileBase and the shower model
    baseHistoParams = configDict.pop('HistoReader')
    calibFile = configDict.pop('CalibFileBase')+'_'+showerModel+'.root'

    # HistoReader property of Generic4VecCorrectionStep for each flavour
    mc2mcHistoReaders = dict(q='HistoReaderLightQuark', g='HistoReaderGluon', c='HistoReaderCJet', b='HistoReaderBJet')

    histNameBase = baseHistoParams.pop('histNameBase')
    for flav in configDict.pop('Flavours'):
        if flav not in mc2mcHistoReaders:
            raise JetCalibConfigError(f'MC2MC: unknown flavour {flav}, expected one of {list(mc2mcHistoReaders)}')
        if flav == 'c':
            configDict['DoCJetCorrection'] = True
        elif flav == 'b':
            configDict['DoBJetCorrection'] = True
        histoParams = dict(varX = baseHistoParams['varX'],varY = baseHistoParams['varY'],
                           histName=f'{histNameBase}_{flav}',
                           inputFile=calibFile)
        configDict[mc2mcHistoReaders[flav]] = histoReaderCfg(flags, f"HistToolMC2MC{flav.upper()}Jet", histoParams)

    configDict['IsMC2MCCorrection'] = True

    return [CompFactory.Generic4VecCorrectionStep("MC2MCCalibStep", **configDict)]

def configureJetDNNCalibStep(flags, **configDict):
    """
    DNNCalib step: DNN based energy (and mass) calibration with an ONNX model.
    """
    configDict.setdefault('OutScale', 'JetDNNScaleMomentum')

    onnxModelPath = PathResolver.FindCalibFile(configDict.pop('ONNXModelFile'))

    #Retrieving variables from YAML
    inputVarArray = configDict.pop('InputVars')
    eScales = configDict['EScales']

    inputVarTools = []

    for i, v in enumerate(inputVarArray):
        if v in ["NPV", "mu"]:
            inputVarTools.append(VarToolCfg(flags, v, Tname="VarToolDNN", isJetVar=False))
        elif v in ["log_e", "log_m"]:
            # InputVariable.cpp's log_e/log_m already compute log(e*scale)/log(m*scale) with the
            # right scale-before-log semantics, so just pass eScale through as this VarTool's Scale.
            inputVarTools.append(VarToolCfg(flags, v, Tname="VarToolDNN", isJetVar=True, Scale=eScales[i]))
        else:
            inputVarTools.append(VarToolCfg(flags, v, Tname="VarToolDNN", isJetVar=True))

    # Note: JetDNNCalibStep recognises log_e/log_m by searching the tool name, so Tname must keep
    # the variable name in it (VarToolCfg appends it)
    configDict["InputVarTools"] = inputVarTools

    # Set-up the ONNX inference tool, pointing its session at the calibration model from the YAML.
    # OnnxRuntimeInferenceToolCfg is ComponentAccumulator-based (picks CPU/CUDA via
    # flags.AthOnnx.ExecutionProvider), but this file builds plain Configurables throughout with no
    # accumulator to merge into, so we use a throwaway local one and keep only the tool. Its
    # OnnxRuntimeSvc registration is discarded here; the service still resolves via Gaudi's
    # auto-create-by-name behaviour, same as before this change.
    from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
    from AthOnnxComps.OnnxRuntimeInferenceConfig import OnnxRuntimeInferenceToolCfg
    onnxAcc = ComponentAccumulator()
    configDict["ORTInferenceTool"] = onnxAcc.popToolsAndMerge(
        OnnxRuntimeInferenceToolCfg(flags, model_fname=onnxModelPath, name="ORTInferenceToolDNN")
    )
    # We cannot return onnxAcc (caller expects the tool instance, not CA), so to  avoid a warning call wasMerged() :
    onnxAcc.wasMerged()

    # Set-up the calibration step
    step = CompFactory.JetDNNCalibStep("DNNCalibStep", **configDict)
    return [step]


#####################
    
calibStepDict = dict(
    Residual = configurePileup1DResidualCalibStep,
    Pileup = configurePileupCalibStep,
    EtaJES = configureEtaJESCalibStep,
    JMS = configureJMSCalibStep,
    GSC = configureGSCCalibStep,
    InSitu = configureInSituCalibStep,
    Smear = configureSmearingCalibStep,
    AF3 = configureAF3Step,
    PtResidual = configurePtResidualStep,
    MC2MC = configureMC2MCStep,
    DNNCalib = configureJetDNNCalibStep,

)

#####################
generatorDict = {
    "Herwigpp": ["Herwigpp", "angular", "cluster"],
    "Herwig7": ["Herwig", "angular", "cluster"],
    "Sherpa": ["Sherpa", "dipole", "cluster"],
    "Pythia8B": ["PythiaB", "dipole", "cluster"],
    "Pythia8": ["Pythia", "dipole", "cluster"]
}

def getSampleMetadata(flags):
    ''' Returns sample type (AF3/FullSim/Data) and run (Run2/Run3/Run4) '''
    # Identify type of sample
    if flags.Input.isMC:
        metaData = GetFileMD(flags.Input.Files[0])
        simFlavour = metaData.get('Simulator','') # ATLFAST3 or FullG4
        if 'ATLFAST3' in simFlavour:
            sampleType = 'AF3'
        else:
            sampleType = 'FullSim'
    else:
        sampleType = 'Data'

    if flags.GeoModel.Run == LHCPeriod.Run2:
        run = 'Run2'
    elif flags.GeoModel.Run == LHCPeriod.Run3:
        run = 'Run3'
    elif flags.GeoModel.Run >= LHCPeriod.Run4:
        run = 'Run4'
    else:
        jcslog.warning('LHCPeriod not recognised')
        run = None

    return sampleType, run

def sequenceForSample(seqBlock, sampleKeys):
    """
    Returns (sequence, matched sample key) for a Sequence sub-block, which is either a plain
    list of steps (matched key None) or a dict keyed by sample type. sampleKeys is the list of
    accepted sample keys, in order of preference. Returns (None, None) if nothing matches.
    """
    if isinstance(seqBlock, list):
        return seqBlock, None
    if isinstance(seqBlock, dict):
        for key in sampleKeys:
            if key in seqBlock:
                return seqBlock[key], key
    return None, None

def calibConfigToToolList(flags, calibSeqKey = None, **configDict):
    """
    Returns a list of instantiated tools for each of the calibration steps. 
    Tools are instantiated by calling functions declared in the calibStepDict dictionary.
    The order of the steps is determined by the Sequence block of the config.

    Parameters:
    -----------
    calibSeqKey: str
        Specifies which sub-block of Sequence to take the calibration sequence from (e.g. Default/T0/Run3 etc.).
        If not set, Default is used unless a "RunX" sub-block exists matching the metadata of the sample.
        Default is also used if the requested sub-block has no entry for this sample type.
    configDict: dict
        A dictionary of config options (usually extracted from a YAML config file).
    """

    sampleKey, runKey = getSampleMetadata(flags)

    # 'MC' can be used in the YAML as a shorthand covering both FullSim and AF3
    sampleKeys = [sampleKey] if sampleKey=='Data' else [sampleKey, 'MC']

    # Ordering of calib steps based on Sequence block and type of sample
    if 'Sequence' not in configDict:
        raise JetCalibConfigError("Sequence block not found in YAML file.")
    seqDict = configDict.pop('Sequence')

    # Use the run-specific sequence if one is supplied for this sample, otherwise Default
    if calibSeqKey is None:
        calibSeqKey = runKey if sequenceForSample(seqDict.get(runKey), sampleKeys)[0] else 'Default'

    if calibSeqKey not in seqDict:
        raise JetCalibConfigError(f"{calibSeqKey} key not found in YAML Sequence block")

    # Extract the step sequence for this sample type
    sequence, matchedKey = sequenceForSample(seqDict[calibSeqKey], sampleKeys)

    # Raise an error if the sequence for this sample could not be identified
    if sequence is None:
        raise JetCalibConfigError(f'No sequence for sample type "{sampleKey}" found in Sequence[{calibSeqKey}] YAML sub-block')

    jcslog.info(f'Using {calibSeqKey} step sequence' + (f' for {matchedKey}' if matchedKey else ''))

    toolList = []
    jcslog.debug('Configuring jet calib steps:')
    for step in sequence:

        if step not in configDict:
            raise JetCalibConfigError(f'Sequence includes step {step} but no YAML block is provided.')

        calibConfig = configDict[step]
        calibConfig.pop('prereqs',{}) # removes the 'prereqs' entry (read by JetCalibToolsCfg)

        # expert option to skip a step
        if calibConfig.pop('NoRun',False):
            jcslog.warning(f'Expert option: Skipping calib step {step}')
            continue

        # Warning: InSitu for MC
        if step=="InSitu" and flags.Input.isMC and not calibConfig.get("CalibrateMC",False):
            jcslog.warning('InSitu step included for MC but CalibrateMC is False - no calibration will be run')

        if step=="MC2MC":
            # Print warning if running MC2MC calibration for data
            if not flags.Input.isMC:
                jcslog.warning('Running MC2MC calibration for data')

            # Skip MC to MC calibration for Pythia8
            generator = next(iter(flags.Input.GeneratorsInfo), '')
            if 'Pythia' in generator:
                jcslog.debug('Skipping MC2MC calibration for Pythia8')
                continue

        # Warning if running AF3 calibration for data or FullSim
        if step=="AF3":
            if not flags.Input.isMC:
                jcslog.warning('Running FastSimulation calibration for data')

            if sampleKey=='FullSim':
                jcslog.warning('Running FastSimulation calibration for full sim')

        calibFunc = calibStepDict.get(step,None)

        if calibFunc is None:
            raise JetCalibConfigError(f'Calibration step {step} is not supported (not found in calibStepDict)')

        # Config can contain run-specific settings in 'RunX:' sub-blocks. All are removed from
        # the configDict, but only the block matching this sample's Run is applied.
        runOverrides = {key: calibConfig.pop(key) for key in ['Run2', 'Run3', 'Run4'] if key in calibConfig}
        for key, value in runOverrides.get(runKey,{}).items():
            jcslog.debug(f'{step}: Applying {runKey} override for {key}')
            if key in calibConfig:
                jcslog.warning(f'{key} will be overwritten by {runKey} settings')
            calibConfig[key] = value

        # Start from ConstitScale. For subsequent steps set InScale to OutScale of previous step
        if len(toolList)==0:
            inScale = 'JetConstitScaleMomentum'
        else:
            inScale = toolList[-1].OutScale

        configInScale = calibConfig.setdefault('InScale', inScale)

        if configInScale!=inScale:
            jcslog.warning(f'InScale set to {configInScale} in YAML config, but expected {inScale} from Sequence ordering -- is this intentional?')


        # each func returns a list (to allow one YAML block to configure multiple steps run in order)
        newToolList = calibFunc(flags, **calibConfig)
        jcslog.debug(f'{step}: InScale = {newToolList[0].InScale}, OutScale = {newToolList[-1].OutScale}')

        toolList += newToolList

    return toolList

def calibToolFromConfigFile(flags, configFile, name = "jetcalib", calibSeqKey = None):
    """
    Returns a JetCalibTool configured with one calibration step per entry
    of the Sequence block, in that order.

    Parameters:
    -----------
    configFile: str
        Path to YAML configuration file
    name: str
        Internal name of the configured jet calib tool
    calibSeqKey: str
        Specifies which sub-block of Sequence to take the calibration sequence from (e.g. Default/T0/Run3 etc.).
        If not set, Default is used unless a "RunX" sub-block exists matching the metadata of the sample.
        Default is also used if the requested sub-block has no entry for this sample type.
    """
    infoMsg = f'Configuring JetCalibTools with {configFile}'
    jcslog.info(infoMsg)

    configDict = load_yaml_cfg(configFile)

    globalSettings = configDict.pop('Global',{})

    calibTool = CompFactory.JetCalibTool(name, CalibSteps=calibConfigToToolList(flags, calibSeqKey, **configDict), **globalSettings)
    return calibTool

def combine(baseDict, extendDict):
    ''' Return baseDict with keys recursively overwritten by extendDict '''
    merged = dict(baseDict)
    for key, value in extendDict.items():
        if isinstance(merged.get(key), dict) and isinstance(value, dict):
            merged[key] = combine(merged[key], value)
        else:
            merged[key] = value
    return merged


def load_yaml_cfg(configFile):
    """
    Load a YAML calibration config. If it has a BaseConfig entry, the base config is loaded
    (recursively) and the keys of this file are merged into it.
    """
    from yaml import safe_load

    configFilePath = PathResolver.FindCalibFile(configFile)
    with open(configFilePath) as yamlFile:
        configDict = safe_load(yamlFile)

    # If configDict includes the 'BaseConfig' keyword, it will be combined with the specified base config file
    baseConfigFile = configDict.pop('BaseConfig',None)
    if not baseConfigFile:
        return configDict
    else:
        jcslog.info(f'Extending base config file {baseConfigFile} with supplied overrides')
        # Combine config files recursively
        baseConfigDict = load_yaml_cfg(baseConfigFile)
        combinedConfig = combine(baseConfigDict, configDict)
        return combinedConfig

class JetCalibConfigError(Exception):
    """ Exception raised for invalid jet calibration config """

    def __init__(self, message):
        super().__init__(message)
        self.message = message

    def __str__(self):
        return self.message
