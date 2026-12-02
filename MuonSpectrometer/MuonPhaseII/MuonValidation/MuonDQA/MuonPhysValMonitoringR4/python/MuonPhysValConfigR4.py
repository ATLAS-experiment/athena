#
#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#

'''
@brief CA-based python configuration for MuonPhysValMonitoringR4
'''

import math

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaMonitoringKernel.GenericMonitoringTool import GenericMonitoringArray
from AthenaCommon.Logging import logging

log = logging.getLogger("MuonPhysValConfigR4")

# summary values, as monitored by the C++ algorithm, and their axis labels
_hitSummaries = {
    "innerSmallHits": "Number of precision hits (inner, small sectors)",
    "innerLargeHits": "Number of precision hits (inner, large sectors)",
    "middleSmallHits": "Number of precision hits (middle, small sectors)",
    "middleLargeHits": "Number of precision hits (middle, large sectors)",
    "outerSmallHits": "Number of precision hits (outer, small sectors)",
    "outerLargeHits": "Number of precision hits (outer, large sectors)",
    "extendedSmallHits": "Number of precision hits (extended, small sectors)",
    "extendedLargeHits": "Number of precision hits (extended, large sectors)",
    "innerSmallHoles": "Number of precision holes (inner, small sectors)",
    "innerLargeHoles": "Number of precision holes (inner, large sectors)",
    "middleSmallHoles": "Number of precision holes (middle, small sectors)",
    "middleLargeHoles": "Number of precision holes (middle, large sectors)",
    "outerSmallHoles": "Number of precision holes (outer, small sectors)",
    "outerLargeHoles": "Number of precision holes (outer, large sectors)",
    "extendedSmallHoles": "Number of precision holes (extended, small sectors)",
    "extendedLargeHoles": "Number of precision holes (extended, large sectors)",
    "innerClosePrecisionHits": "Number of close precision hits (inner)",
    "middleClosePrecisionHits": "Number of close precision hits (middle)",
    "outerClosePrecisionHits": "Number of close precision hits (outer)",
    "extendedClosePrecisionHits": "Number of close precision hits (extended)",
    "innerTriggerEtaHits": "Number of trigger eta hits (inner)",
    "innerTriggerPhiHits": "Number of trigger phi hits (inner)",
    "middleTriggerEtaHits": "Number of trigger eta hits (middle)",
    "middleTriggerPhiHits": "Number of trigger phi hits (middle)",
    "outerTriggerEtaHits": "Number of trigger eta hits (outer)",
    "outerTriggerPhiHits": "Number of trigger phi hits (outer)",
    "innerTriggerEtaHoles": "Number of trigger eta holes (inner)",
    "innerTriggerPhiHoles": "Number of trigger phi holes (inner)",
    "middleTriggerEtaHoles": "Number of trigger eta holes (middle)",
    "middleTriggerPhiHoles": "Number of trigger phi holes (middle)",
    "outerTriggerEtaHoles": "Number of trigger eta holes (outer)",
    "outerTriggerPhiHoles": "Number of trigger phi holes (outer)",
    "sTgcPadHits": "Number of sTGC pad hits",
}


def _histName(tool, variable):
    # the histogram names carry their directory, e.g. Muons_Prompt_Kinematics_Inclusive_pt
    return f"{tool.HistPath}/{variable}".replace("/", "_")


def _define1D(tool, variable, title, xbins, xmin, xmax):
    tool.defineHistogram(f"{variable};{_histName(tool, variable)}", path="EXPERT", type="TH1D", opt="Sumw2",
                         title=title, xbins=xbins, xmin=xmin, xmax=xmax)


def _defineEfficiency(tool, title):
    for variable, label, xbins, xmin, xmax in [("pt", "truth p_{T} [GeV]", 50, 5., 105.),
                                               ("eta", "truth #eta", 54, -2.7, 2.7),
                                               ("phi", "truth #phi [rad]", 60, -math.pi, math.pi)]:
        tool.defineHistogram(f"isReconstructed,{variable};{_histName(tool, variable)}", path="EXPERT",
                             type="TEfficiency", title=f"{title};{label};Efficiency",
                             xbins=xbins, xmin=xmin, xmax=xmax)


def _defineKinematics(tool, objects):
    _define1D(tool, "pt", f"{objects}: p_{{T}};p_{{T}} [GeV];{objects}", 100, 0., 200.)
    _define1D(tool, "eta", f"{objects}: #eta;#eta;{objects}", 60, -3., 3.)
    _define1D(tool, "phi", f"{objects}: #phi;#phi [rad];{objects}", 64, -math.pi, math.pi)
    _define1D(tool, "charge", f"{objects}: charge;charge [e];{objects}", 3, -1.5, 1.5)


def RecoKinematicsMonTools(flags, container, categories, authors):
    array = GenericMonitoringArray(flags, "RecoKinematics", [categories, ["Inclusive"] + authors])
    for postfix, tool in array.Tools.items():
        category, author = array.Accessors[postfix]
        tool.HistPath = f"{container}/{category}/Kinematics/{author}"
        _defineKinematics(tool, "Muons" if author == "Inclusive" else f"{author} muons")
    return array.toolList()


def TruthKinematicsMonTools(flags, container, categories):
    array = GenericMonitoringArray(flags, "TruthKinematics", [categories])
    for postfix, tool in array.Tools.items():
        category, = array.Accessors[postfix]
        tool.HistPath = f"{container}/{category}/TruthKinematics"
        _defineKinematics(tool, "Truth muons")
    return array.toolList()


def HitSummaryMonTools(flags, container, categories):
    array = GenericMonitoringArray(flags, "HitSummary", [categories])
    for postfix, tool in array.Tools.items():
        category, = array.Accessors[postfix]
        tool.HistPath = f"{container}/{category}/HitSummary/Inclusive"
        for variable, label in _hitSummaries.items():
            _define1D(tool, variable, f"{variable};{label};Muons", 21, -0.5, 20.5)
    return array.toolList()


def EfficiencyMonTools(flags, container, categories, authors):
    array = GenericMonitoringArray(flags, "Efficiency", [categories, ["Inclusive"] + authors])
    for postfix, tool in array.Tools.items():
        category, author = array.Accessors[postfix]
        tool.HistPath = f"{container}/{category}/Efficiency/{author}"
        _defineEfficiency(tool, f"Muon efficiency ({'any author' if author == 'Inclusive' else author})")
    return array.toolList()


def SegmentEfficiencyMonTools(flags, container, categories, chambers):
    array = GenericMonitoringArray(flags, "SegmentEfficiency", [categories, ["Inclusive"] + chambers])
    for postfix, tool in array.Tools.items():
        category, chamber = array.Accessors[postfix]
        tool.HistPath = f"{container}/{category}/SegmentEfficiency/{chamber}"
        _defineEfficiency(tool, f"Segment efficiency ({'all chambers' if chamber == 'Inclusive' else chamber})")
    return array.toolList()


def PhysValMuonR4Cfg(flags, name="muphysvalR4", **kwargs):
    acc = ComponentAccumulator()

    if not flags.Input.isMC:
        log.error("Phase II muon validation is only implemented for simulation at the moment, not for data")
        return acc

    container = kwargs.setdefault("MuonContainerName", "Muons")
    categories = kwargs.setdefault("Categories", ["Prompt"])
    authors = kwargs.setdefault("SelectMuonAuthors",
                                ["MuidCo", "STACO", "MuTagIMO", "MuidSA", "CaloTag", "CaloScore"])
    chambers = kwargs.setdefault("Chambers",
                                 ["BIS", "BIL", "BMS", "BML", "BOS", "BOL", "BEE",
                                  "EIS", "EIL", "EMS", "EML", "EOS", "EOL", "EES", "EEL"])
    kwargs.setdefault("RecoKinematicsMonTools", RecoKinematicsMonTools(flags, container, categories, authors))
    kwargs.setdefault("TruthKinematicsMonTools", TruthKinematicsMonTools(flags, container, categories))
    kwargs.setdefault("HitSummaryMonTools", HitSummaryMonTools(flags, container, categories))
    kwargs.setdefault("EfficiencyMonTools", EfficiencyMonTools(flags, container, categories, authors))
    kwargs.setdefault("SegmentEfficiencyMonTools", SegmentEfficiencyMonTools(flags, container, categories, chambers))

    acc.addEventAlgo(CompFactory.MuonPhysValMonitoringR4.MuonPhysValMonitoringAlgR4(name, **kwargs))
    return acc
