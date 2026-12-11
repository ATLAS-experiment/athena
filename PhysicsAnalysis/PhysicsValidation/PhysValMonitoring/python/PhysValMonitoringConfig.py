#
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#

'''@file PhysValMonitoringConfig.py
@author T. Strebler
@date 2022-06-16
@brief Main CA-based python configuration for PhysValMonitoring
'''

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaCommon.CFElements import seqAND

from AthenaCommon.Logging import logging
logger = logging.getLogger("PhysValMonitoringConfig")


def GoodRunsListSelectionToolCfg(flags, grls, **kwargs):
    from GoodRunsLists.GoodRunsListsDictionary import getGoodRunsLists
    all_grls = getGoodRunsLists()  # this is a Dict[str, List[str]]
    all_grl_flattened = [grl for grls in all_grls.values() for grl in grls]

    acc = ComponentAccumulator()

    if isinstance(grls, str):
        raise TypeError("grls must be an iterable of GRLs, e.g. [%s]" % grls)

    resolved_grls = []
    for grl in grls:
        if grl.endswith(".xml"):
            if grl not in all_grl_flattened:
                logger.warning("GRL '%s' is not in the reccomended GRLs, using it as is.", grl)
            resolved_grls.append(grl)
        else:
            if grl in all_grls:
                resolved_grls.extend(all_grls[grl])
            else:
                raise ValueError(f"GRL name '{grl}' not found in the available GRLs. Available GRL names: %s" % all_grls.keys())

    tool = CompFactory.GoodRunsListSelectionTool(name="GoodRunsListSelectionTool",
                                                 GoodRunsListVec=resolved_grls,
                                                 PassThrough=False,
                                                 **kwargs)
    acc.setPrivateTools(tool)
    return acc


def GoodRunListSelectionAlgCfg(flags, **kwargs):
    acc = ComponentAccumulator()
    kwargs.setdefault('GoodRunsListSelectionTool', acc.popToolsAndMerge(
                      GoodRunsListSelectionToolCfg(flags, grls=flags.PhysVal.GRLs)))

    alg = CompFactory.GRLSelectorAlg(
        'GRLSelectorAlg', Tool=kwargs['GoodRunsListSelectionTool'], grlKey="EventInfo.passGRL")
    acc.addEventAlgo(alg)
    return acc


def PhysValMonitoringCfg(flags, name="PhysValMonManager", tools=None, **kwargs):
    acc = ComponentAccumulator()

    if tools is None:
        tools = []

    if (flags.PhysVal.doExample and
        flags.PhysVal.Example.useLegacy):
        from PhysValMonitoring.PhysValExampleConfig import PhysValExampleCfg
        tools.append(acc.popToolsAndMerge(PhysValExampleCfg(flags)))

    if (flags.PhysVal.doInDet and
        flags.PhysVal.InDet.useLegacy):
        from InDetPhysValMonitoring.InDetPhysValMonitoringConfig import (
            InDetPhysValMonitoringToolCfg)
        tools.append(acc.popToolsAndMerge(InDetPhysValMonitoringToolCfg(flags)))

    if (flags.PhysVal.doInDetLargeD0 and
        flags.PhysVal.InDetLargeD0.useLegacy):
        from InDetPhysValMonitoring.InDetPhysValMonitoringConfig import (
            InDetLargeD0PhysValMonitoringToolCfg)
        tools.append(acc.popToolsAndMerge(
            InDetLargeD0PhysValMonitoringToolCfg(flags)))

    if (flags.PhysVal.doBtag and
        flags.PhysVal.Btag.useLegacy):
        from JetTagDQA.JetTagDQAConfig import PhysValBTagCfg
        tools.append(acc.popToolsAndMerge(PhysValBTagCfg(flags)))

    if (flags.PhysVal.doMET and
        flags.PhysVal.MET.useLegacy):
        from MissingEtDQA.MissingEtDQAConfig import PhysValMETCfg
        tools.append(acc.popToolsAndMerge(PhysValMETCfg(flags)))

    if (flags.PhysVal.doEgamma and
        flags.PhysVal.Egamma.useLegacy):
        from EgammaPhysValMonitoring.EgammaPhysValMonitoringConfig import (
            EgammaPhysValMonitoringToolCfg)
        tools.append(acc.popToolsAndMerge(
            EgammaPhysValMonitoringToolCfg(flags, useOQQuality=flags.PhysVal.applyAllDataCleaning)))

    if (flags.PhysVal.doTau and
        flags.PhysVal.Tau.useLegacy):
        tauContainers = ["TauJets"]
        if flags.Tau.TauMuonRM_isAvailable:
            tauContainers += ["TauJets_MuonRM"]
        if flags.Tau.TauEleRM_isAvailable:
            tauContainers += ["TauJets_EleRM"]
        from TauDQA.TauDQAConfig import PhysValTauCfg
        for container in tauContainers:
            tools.append(acc.popToolsAndMerge(PhysValTauCfg(
                flags, TauContainerName=container)))

    if (flags.PhysVal.doDiTau and
        flags.PhysVal.DiTau.useLegacy):
        from DiTauDQA.DiTauDQAConfig import PhysValDiTauCfg
        tools.append(acc.popToolsAndMerge(PhysValDiTauCfg(flags)))

    if (flags.PhysVal.doJet and
        flags.PhysVal.Jet.useLegacy):
        from JetValidation.JetValidationConfig import PhysValJetCfg
        tools.append(acc.popToolsAndMerge(PhysValJetCfg(flags)))

    if (flags.PhysVal.doTopoCluster and
        flags.PhysVal.TopoCluster.useLegacy):
        from PFODQA.ClusterDQAConfig import PhysValClusterCfg
        tools += acc.popToolsAndMerge(PhysValClusterCfg(flags))

    if (flags.PhysVal.doZee and
        flags.PhysVal.Zee.useLegacy):
        from ZeeValidation.ZeeValidationMonToolConfig import PhysValZeeCfg
        tools.append(acc.popToolsAndMerge(PhysValZeeCfg(flags)))

    if (flags.PhysVal.doPFlow and
        flags.PhysVal.PFlow.useLegacy):
        from PFODQA.PFPhysValConfig import PhysValPFOCfg
        tools += acc.popToolsAndMerge(PhysValPFOCfg(flags))

    if (flags.PhysVal.doMuon and
        flags.PhysVal.Muon.useLegacy):
        from MuonPhysValMonitoring.MuonPhysValConfig import PhysValMuonCfg
        tools.append(acc.popToolsAndMerge(PhysValMuonCfg(flags)))

    if (flags.PhysVal.doLRTMuon and
        flags.PhysVal.LRTMuon.useLegacy):
        from MuonPhysValMonitoring.MuonPhysValConfig import PhysValLRTMuonCfg
        tools.append(acc.popToolsAndMerge(PhysValLRTMuonCfg(flags)))

    if (flags.PhysVal.doLLPSecVtx and
        flags.PhysVal.LLPSecVtx.useLegacy):
        from InDetSecVertexValidation.InDetSecVertexValidationConfig import (
            PhysValSecVtxCfg)
        tools.append(acc.popToolsAndMerge(PhysValSecVtxCfg(flags)))

    # create the sequence, so that the main algorithm is not executed if the GRL or event cleaning fails
    acc.addSequence(seqAND("PhysValSequence"))

    if flags.PhysVal.applyAllDataCleaning or flags.PhysVal.applyGRL:
        if (flags.Input.isMC):
            raise ValueError("applyGRL (or applyAllDataCleaning) is not supported for MC data, please disable it.")
        acc.merge(GoodRunListSelectionAlgCfg(flags),
                sequenceName="PhysValSequence")
    if flags.PhysVal.applyAllDataCleaning or flags.PhysVal.applyEventStatusSelection:
        if (flags.Input.isMC):
            raise ValueError("applyEventStatusSelection (or applyAllDataCleaning) is not supported for MC data, please disable it.")
        acc.addEventAlgo(CompFactory.CP.EventStatusSelectionAlg("EventStatusSelectionAlg", FilterKey="EventErrorState",
                        FilterDescription="selecting events without any error state set"), sequenceName="PhysValSequence")

    # Legacy PhysVal
    if tools:
        kwargs.setdefault("FileKey", "PhysVal")
        kwargs.setdefault("Environment", "altprod")
        kwargs.setdefault("ManualDataTypeSetup", True)
        kwargs.setdefault("DataType", "monteCarlo")
        kwargs.setdefault("ManualRunLBSetup", True)
        kwargs.setdefault("Run", 1)
        kwargs.setdefault("LumiBlock", 1)
        kwargs.setdefault("AthenaMonTools", tools)
        
        acc.addEventAlgo(CompFactory.AthenaMonManager(
            name, **kwargs), sequenceName="PhysValSequence")

        acc.addService(CompFactory.THistSvc(
            Output=[f"PhysVal DATAFILE='{flags.PhysVal.OutputFileName}' OPT='RECREATE'"]))

    if (flags.PhysVal.doExample and
        not flags.PhysVal.Example.useLegacy):
        from PhysValMonitoring.PhysValExampleConfig import PhysValExampleGMCfg
        acc.merge(PhysValExampleGMCfg(flags), sequenceName="PhysValSequence")

    if (flags.PhysVal.doInDet and
        not flags.PhysVal.InDet.useLegacy):
        logger.warning("InDet PhysVal doesn't yet have new "
                       "GenericMonitoringTool-based implementation")

    if (flags.PhysVal.doInDetLargeD0 and
        not flags.PhysVal.InDetLargeD0.useLegacy):
        logger.warning("InDetLargeD0 PhysVal doesn't yet have new "
                       "GenericMonitoringTool-based implementation")

    if (flags.PhysVal.doBtag and
        not flags.PhysVal.Btag.useLegacy):
        from JetTagDQA.JetTagDQAConfig import PhysValBTagGMCfg
        acc.merge(PhysValBTagGMCfg(flags), sequenceName="PhysValSequence")

    if (flags.PhysVal.doMET and
        not flags.PhysVal.MET.useLegacy):
        from MissingEtDQA.MissingEtDQAConfig import PhysValMETGMCfg
        acc.merge(PhysValMETGMCfg(flags, usePFlow=True), sequenceName="PhysValSequence")
        acc.merge(PhysValMETGMCfg(flags, usePFlow=False), sequenceName="PhysValSequence")

    if (flags.PhysVal.doEgamma and
        not flags.PhysVal.Egamma.useLegacy):
        from EgammaPhysValMonitoring.EgammaPhysValMonitoringConfig import (
            EgammaPhysValMonitoringGMCfg)
        acc.merge(EgammaPhysValMonitoringGMCfg(flags), sequenceName="PhysValSequence")

    if (flags.PhysVal.doTau and
        not flags.PhysVal.Tau.useLegacy):
        from TauDQA.TauDQAConfig import PhysValTauGMCfg
        acc.merge(PhysValTauGMCfg(flags), sequenceName="PhysValSequence")

    if (flags.PhysVal.doDiTau and
        not flags.PhysVal.DiTau.useLegacy):
        from DiTauDQA.DiTauDQAConfig import PhysValDiTauGMCfg
        acc.merge(PhysValDiTauGMCfg(flags), sequenceName="PhysValSequence")

    if (flags.PhysVal.doJet and
        not flags.PhysVal.Jet.useLegacy):
        logger.warning("Jet PhysVal doesn't yet have new "
                       "GenericMonitoringTool-based implementation")

    if (flags.PhysVal.doTopoCluster and
        not flags.PhysVal.TopoCluster.useLegacy):
        from PFODQA.ClusterDAQConfig import PhysValClusterGMCfg
        acc.merge(PhysValClusterGMCfg(flags), sequenceName="PhysValSequence")

    if (flags.PhysVal.doZee and
        not flags.PhysVal.Zee.useLegacy):
        logger.warning("Zee PhysVal doesn't yet have new "
                       "GenericMonitoringTool-based implementation")

    if (flags.PhysVal.doPFlow and
        not flags.PhysVal.PFlow.useLegacy):
        from PFODQA.PFPhysValConfig import PhysValPFOGMCfg
        acc.merge(PhysValPFOGMCfg(flags), sequenceName="PhysValSequence")

    if (flags.PhysVal.doMuon and
        not flags.PhysVal.Muon.useLegacy):
            from MuonPhysValMonitoringR4.MuonPhysValConfigR4 import PhysValMuonR4Cfg
            acc.merge(PhysValMuonR4Cfg(flags), sequenceName="PhysValSequence")

    if (flags.PhysVal.doLRTMuon and
        not flags.PhysVal.LRTMuon.useLegacy):
        logger.warning("LRTMuon PhysVal doesn't yet have new "
                       "GenericMonitoringTool-based implementation")

    if (flags.PhysVal.doLLPSecVtx and
        not flags.PhysVal.LLPSecVtx.useLegacy):
        logger.warning("LLPSecVtx PhysVal doesn't yet have new "
                       "GenericMonitoringTool-based implementation")

    acc.addService(CompFactory.THistSvc(
        Output=[f"EXPERT DATAFILE='{flags.PhysVal.OutputFileName}' OPT='RECREATE'"]))

    return acc
