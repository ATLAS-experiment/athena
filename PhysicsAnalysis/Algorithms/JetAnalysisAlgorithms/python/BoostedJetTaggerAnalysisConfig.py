# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

import os
import re

from AnalysisAlgorithmsConfig.ConfigBlock import ConfigBlock
from BoostedJetTaggers.BoostedJetTaggerCPConfig import JSSTaggerToolFromConfigFile
from AnaAlgorithm.DualUseConfig import isAthena


def _setTool(alg, handleName, tool):
    """Attach a tool built with CompFactory to a CP algorithm (dual use)."""
    if isAthena:
        # In this case the tool is a regular configurable and the usual syntax works:
        setattr(alg, handleName, tool)
    else:
        # AnalysisBase : use the special JetAnalysisCommon syntax to propagate the config of this tool:
        tool.toToolInAnaAlg(alg, handleName)


class BoostedJetTaggerAnalysisConfig (ConfigBlock) :
    """the ConfigBlock for the Boosted Jet Tagger tool sequence"""

    def __init__ (self) :
        super (BoostedJetTaggerAnalysisConfig, self).__init__ ()
        self.setBlockName('BoostedJetTagger')

        self.addOption ('containerName', '', type=str,
            noneAction='error',
            info="the name of the input container.",
            meta={'role':'containerRef'})

        self.addOption ('ConfigFile', None, type=str,
            noneAction='error',
            info="the tagger configuration file (YAML)")

        self.addOption ('WP', None, type=str,
            noneAction='error',
            info="the working point selection to apply.")

    def instanceName (self) :
        """Return the instance name for this block"""
        name = os.path.splitext(os.path.basename(self.ConfigFile))[0]
        return re.sub(r'[^A-Za-z0-9_]', '_', f"{self.containerName}_BoostedJetTagger_{name}_{self.WP}")

    def makeAlgs (self, config) :

        configFile = self.ConfigFile

        jss_tool, decorations = JSSTaggerToolFromConfigFile(config.flags, configFile, WP=self.WP, jetContainer=self.containerName)
        taggedName = decorations["tagged"]

        alg = config.createAlgorithm('CP::AsgSelectionAlg',
                                     f"BoostedJetTaggerSelectionAlg_{decorations['prefix']}")
        _setTool(alg, "selectionTool", jss_tool)
        alg.particles = config.readName(self.containerName)
        alg.selectionDecoration = taggedName + "_%SYS%,as_char"

        config.addOutputVar(self.containerName, taggedName + "_%SYS%", taggedName)
