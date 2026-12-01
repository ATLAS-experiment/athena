# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# AnaAlgorithm import(s):
from AnalysisAlgorithmsConfig.ConfigBlock import ConfigBlock
from AnalysisAlgorithmsConfig.ConfigAccumulator import DataType
from AthenaConfiguration.Enums import LHCPeriod
from Campaigns.Utils import Campaign
from TriggerAnalysisAlgorithms.TriggerAnalysisConfig import TriggerAnalysisBlock
from TriggerAnalysisAlgorithms.TriggerAnalysisSFConfig import trigger_set

def configure_emulationTool(alg, config, emulatedChains):
    # Configuration adapted from
    # https://gitlab.cern.ch/atlas/athena/-/blob/main/Trigger/TrigEmulation/TrigBtagEmulationTool/python/TrigBtagEmulationToolConfig.py
    decisionTool = TriggerAnalysisBlock.makeTriggerDecisionTool(config)
    config.addPrivateTool( 'trigEmulationTool',
                           'Trig::TrigBtagEmulationTool' )
    trigEmulationTool = alg.trigEmulationTool

    from TrigBtagEmulationTool.TrigBtagEmulationToolHelpers import (
            TrigBtagEmulation_kwargs)
    tool_kwargs = TrigBtagEmulation_kwargs(config.flags, emulatedChains)
    for prop, value in tool_kwargs.items():
        setattr(trigEmulationTool, prop, value)

    trigEmulationTool.TrigDecisionTool = (
            f"{decisionTool.getType()}/{decisionTool.getName()}")

    config.addPrivateTool( 'trigEmulationTool.JM_a4tcemsubjes_CNT',
                           'Trig::JetManagerTool' )
    a4tcemsubjesJet = ('HLT_xAOD__JetContainer_a4tcemsubjesFS'
                       if config.campaign() is Campaign.MC20a or config.dataYear()==2016
                       else 'HLT_xAOD__JetContainer_a4tcemsubjesISFS')
    trigEmulationTool.JM_a4tcemsubjes_CNT.JetContainerName = a4tcemsubjesJet
    trigEmulationTool.JM_a4tcemsubjes_CNT.LHCPeriod = 2

    config.addPrivateTool( 'trigEmulationTool.JM_Split_CNT',
                        'Trig::JetManagerTool' )
    trigEmulationTool.JM_Split_CNT.JetContainerName = 'HLT_xAOD__JetContainer_SplitJet'
    trigEmulationTool.JM_Split_CNT.LHCPeriod = 2

    if not(config.campaign() is Campaign.MC20a or config.dataYear()==2016):
        config.addPrivateTool( 'trigEmulationTool.JM_GSC_CNT',
                               'Trig::JetManagerTool' )
        trigEmulationTool.JM_GSC_CNT.JetContainerName = 'HLT_xAOD__JetContainer_GSCJet'
        trigEmulationTool.JM_GSC_CNT.LHCPeriod = 2


class JetTriggerMatchingBlock (ConfigBlock):

    def __init__ (self) :
        super().__init__()
        self.addOption ('triggerChainsPerYear', {}, type=dict,
                        info="a dictionary with key (string) the year and value (list of "
                        "strings) the trigger chains.")
        self.addOption ('includeAllYearsPerRun', False, type=bool,
                        info="all configured years in the LHC run will "
                        "be included in all jobs.")
        self.addOption ('removeHLTPrefix', True, type=bool,
                        info="remove the HLT prefix from trigger chain names.")
        self.addOption ('containerName', '', type=str,
                        info="the input jet container, with a possible selection, in "
                        "the format `container` or `container.selection`.",
                        meta={'role':'containerRef'})
        self.addOption ('runL1Matching', True, type=bool,
                        info="Add L1 matching decorations")
        self.addOption ('runHLTMatching', True, type=bool,
                        info="Add HLT matching decorations")
        self.addOption ('matchAllEvents', False, type=bool,
                        info="match also in events where the trigger did not fire, "
                        "using only the L1 RoI and HLT jet containers and not the "
                        "trigger navigation (for efficiency measurements).")
        self.addOption ('runRun2HLTEmulation', True, type=bool,
                        info="Run HLT jet trigger emulation for Run 2")
        self.addOption ('useHLTSmallRJets', True, type=bool,
                        info="use HLT small-R jets for matching, even for large-R jet triggers")
        self.addOption ('l1dR', 0.4, type=float,
                        info="ΔR cone for the L1 (jFEX) trigger matching "
                        "(sets CP::JetTriggerDecoratorAlg.l1dR_cut). Default 0.4 "
                        "matches the algorithm's own default.")
        self.addOption ('hltDR', 0.4, type=float,
                        info="ΔR cone for the HLT trigger matching "
                        "(sets CP::JetTriggerDecoratorAlg.hltDR_cut). Default 0.4 "
                        "matches the algorithm's own default.")

    def instanceName (self) :
        """Return the instance name for this block"""
        return self.containerName


    def makeAlgs (self, config) :

        triggers = trigger_set(config, self.triggerChainsPerYear,
                               self.includeAllYearsPerRun)
        decisionTool = TriggerAnalysisBlock.makeTriggerDecisionTool(config)

        for chain in triggers:
            chain_noHLT = chain.replace("HLT_", "")
            chain_out = chain_noHLT if self.removeHLTPrefix else chain
            chain_out = chain_out.replace("-","_").replace(".","p")

            alg = config.createAlgorithm( 'CP::JetTriggerDecoratorAlg',
                                          'JetTriggerDecoratorAlg_' + chain_out )

            alg.trigger = chain

            alg.HLTJets = "HLT_AntiKt4EMPFlowJets_subresjesgscIS_ftf_bJets"

            if "a10" in chain and not self.useHLTSmallRJets:
                if "a10r" in chain:
                    alg.HLTJets = ("HLT_xAOD__JetContainer_a10r_tcemsubjesFS"
                                   if config.campaign() is Campaign.MC20a or config.dataYear()<=2016
                                   else "HLT_xAOD__JetContainer_a10r_tcemsubjesISFS")
                else:
                    if config.dataYear()==2015:
                        alg.HLTJets = "HLT_xAOD__JetContainer_a10tclcwsubFS"
                    elif config.campaign() is Campaign.MC20a or config.dataYear()==2016:
                        alg.HLTJets = "HLT_xAOD__JetContainer_a10tclcwsubjesFS"
                    else:
                        alg.HLTJets = "HLT_xAOD__JetContainer_a10ttclcwjesFS"

            # To add missing HLT jets -- only for buggy triggers
            # These extra jets are added because of bug in trigger navigation
            # Will be removed once bug fixed at DAOD level
            alg.triggerBugList = [
                "HLT_j80c_020jvt_j55c_020jvt_j28c_020jvt_j20c_020jvt_SHARED_2j20c_020jvt_bdl1d77_pf_ftf_presel2c20XX2c20b85_L1J45p0ETA21_3J15p0ETA25",
                "HLT_j75c_020jvt_j50c_020jvt_j25c_020jvt_j20c_020jvt_SHARED_2j20c_020jvt_bgn177_pf_ftf_presel2c20XX2c20b85_L1J45p0ETA21_3J15p0ETA25"
            ]

            alg.TrigDecisionTool = f"{decisionTool.getType()}/{decisionTool.getName()}"

            alg.matchAllEvents = self.matchAllEvents
            alg.doL1Matching = self.runL1Matching
            alg.doHLTMatching = self.runHLTMatching
            alg.jets = config.readName (self.containerName)

            # Phase-I L1Calo (jFEX) vs legacy L1Calo is not a user choice — it is
            # fixed by the data-taking year (data 2024+) and the MC campaign
            # (mc23e/mc23g). Determine it automatically from the config metadata.
            if config.dataType() is DataType.Data:
                usePhaseIL1 = config.dataYear() >= 2024
            else:
                usePhaseIL1 = config.campaign() in (Campaign.MC23e, Campaign.MC23g)
            alg.usePhaseIL1 = usePhaseIL1
            alg.l1dR_cut = self.l1dR
            alg.hltDR_cut = self.hltDR

            if (config.geometry() is LHCPeriod.Run2 and self.runHLTMatching
                and self.runRun2HLTEmulation):
                alg.useEmulationTool = True
                configure_emulationTool(alg, config, [chain])

            decorations = []
            if self.runL1Matching:
                decorations += [('L1Et', 'L1et', 'float'), ('L1Eta', 'L1eta', 'float'),
                                ('L1Phi', 'L1phi', 'float'), ('L1DR', 'L1dr', 'float'),
                                ('L1Threshold', 'L1thresholds', 'vector_int')]
            if self.runHLTMatching:
                decorations += [('HLTPt', 'HLTpt', 'float'), ('HLTEta', 'HLTeta', 'float'),
                                ('HLTPhi', 'HLTphi', 'float'), ('HLTDR', 'HLTdr', 'float'),
                                ('HLTThreshold', 'HLTthresholds', 'vector_int')]
            for prop, var, auxType in decorations:
                outputName = "match_" + chain_out + "_" + var
                setattr(alg, prop, outputName + "_%SYS%")
                config.addOutputVar (self.containerName,
                                     outputName + "_%SYS%",
                                     outputName, noSys=True, auxType=auxType)
