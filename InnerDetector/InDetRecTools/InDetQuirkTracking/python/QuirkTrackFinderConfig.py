# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Configuration of the quirk track finding algorithm and of its fitting tool.

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory


def QuirkScanFitToolCfg(flags, name="QuirkScanFitTool", **kwargs):
    """Fit of the two momenta and the string tension to the space points."""
    acc = ComponentAccumulator()
    acc.setPrivateTools(
        CompFactory.InDet.QuirkScanFitTool(name, **kwargs))
    return acc


def QuirkTrackFinderCfg(flags, name="QuirkTrackFinderAlg", toolKwargs=None,
                        **kwargs):
    acc = ComponentAccumulator()
    if "QuirkTrackFinderTool" not in kwargs:
        kwargs.setdefault("QuirkTrackFinderTool",
                          acc.popToolsAndMerge(
                              QuirkScanFitToolCfg(flags, **(toolKwargs or {}))))
    kwargs.setdefault("OutputTracks", "InDetQuirkTrackParticles")
    acc.addEventAlgo(CompFactory.InDet.QuirkTrackFinderAlg(name, **kwargs))
    return acc
