# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
## ################################################
"""
JetCalibAlgConfig

This module currently demonstrates a ConfigBlock for a single JetCalibAlg using the new Jet calibration tools.
"""
# AnaAlgorithm import(s):
from AnalysisAlgorithmsConfig.ConfigBlock import ConfigBlock
from AnaAlgorithm.DualUseConfig import isAthena
from AthenaCommon.Logging import logging

# Jet config imports
from JetCalibTools.JetCalibStepsConfig import calibToolFromConfigFile

log = logging.getLogger('JetCalibAlgConfig')

class JetCalibAlgConfig(ConfigBlock):
    
    def __init__(self):
        super().__init__()

        self.addOption('inputJets', '', type=str,
            info="the name of the input jet container, also used to look up the "
            "default calibration configuration.")
        self.addOption('calibratedJets', '', type=str, meta={'role':'container'},
            info="the name of the output (calibrated) jet container.")
        self.addOption('context', 'AnalysisLatest', type=str,
            info="the calibration context used to look up the default calibration "
            "configuration file.")
        self.addOption('CalibFile', '', type=str,
            info="expert override: path to the calibration configuration file to "
            "use instead of the default looked up from `context` and `inputJets`. "
            "A warning is printed if it differs from the default.")

    @staticmethod
    def _resolve(path):
        """Resolve a config file path the same way load_yaml_cfg does, for comparison."""
        import os
        # PathResolver logs an ERROR for absolute paths, so don't pass them to it
        if os.path.isabs(path):
            return os.path.realpath(path)
        from PathResolver import PathResolver
        resolved = PathResolver.FindCalibFile(path)
        return os.path.realpath(resolved) if resolved else path

    def instanceName (self) :
        """Return the instance name for this block"""
        return self.calibratedJets

    def makeAlgs(self, config):

        if not isAthena and not config.getContainerMeta('EventInfo', 'OnnxEnabled', False):
            # In AnalysisBase the mock-up classes from JetAnalysisCommon are unable
            # to configure services. We must create those needed before configuring the algorithms
            #  which need them. Here we create the OnnxRuntimeSvc needed for the DNN calib step
            config.createService("AthOnnx::OnnxRuntimeSvc","OnnxRuntimeSvc") 

        config.setSourceName (self.calibratedJets, self.inputJets, originalName = self.inputJets)

        if config.wantCopy (self.calibratedJets) :
            alg = config.createAlgorithm( 'CP::AsgShallowCopyAlg', 'JetShallowCopyAlg' )
            alg.input = config.readName (self.calibratedJets)
            alg.output = config.copyName (self.calibratedJets)

        alg = config.createAlgorithm('CP::JetCalibAlg', 'JetCalibAlg')
        alg.jets = config.readName(self.calibratedJets)

        # Find default calibration config file for this jet collection and context
        from JetCalibTools.JetCalibToolsCfg import get_calib_cfg_path, get_jet_collection_name
        jetcollection = self.inputJets
        if jetcollection.endswith('Jets'):
            jetcollection = jetcollection[:-4]
        jetcollection = get_jet_collection_name(jetcollection)
        try:
            defaultCalibFile = get_calib_cfg_path(self.context, jetcollection)
        except KeyError:
            # No default for this collection/context: only fatal if no override given
            if not self.CalibFile:
                raise
            defaultCalibFile = None

        # Override with user-specified file if provided, and print a warning if this does not match the default
        if self.CalibFile:
            calibFile = self.CalibFile
            if defaultCalibFile is None:
                log.warning(f"No default calibration for '{jetcollection}' in context "
                            f"'{self.context}'; using user-specified {calibFile}")
            elif self._resolve(calibFile) != self._resolve(defaultCalibFile):
                log.warning(f"Overriding default calibration config file {defaultCalibFile} "
                            f"with user-specified {calibFile}")
        else:
            calibFile = defaultCalibFile

        calibtool = calibToolFromConfigFile(config.flags, calibFile, name=self.inputJets+"Calib")
        
        if isAthena:
            # In this case calibtool is a regular configurable and the usual syntax works:
            alg.calibrationTool = calibtool
        else:
            # AnalysisBase : use the special JetAnalysisCommon syntax to propagate the config of this tool:
            calibtool.toToolInAnaAlg(alg, "calibrationTool")
