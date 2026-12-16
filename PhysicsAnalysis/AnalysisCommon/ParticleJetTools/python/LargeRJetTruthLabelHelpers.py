# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Python access to the LargeRJetTruthLabel enum (ParticleJetTools/LargeRJetLabelEnum.h),
so configurations can use label names instead of integers."""


def _enum():
    import ROOT
    return ROOT.LargeRJetTruthLabel


def largeRJetTruthLabelToInt(name):
    """Integer value decorated on the jet for a label name, e.g. 'Wqq' -> 2.
    Integers are passed through unchanged."""
    if isinstance(name, int):
        return name
    LRJ = _enum()
    value = LRJ.stringToEnum(name)
    if value == LRJ.UNKNOWN:
        raise ValueError(f"Unknown LargeRJetTruthLabel '{name}'")
    return LRJ.enumToInt(value)


def largeRJetTruthLabelsToInt(names):
    """List version of largeRJetTruthLabelToInt."""
    return [largeRJetTruthLabelToInt(name) for name in names]
