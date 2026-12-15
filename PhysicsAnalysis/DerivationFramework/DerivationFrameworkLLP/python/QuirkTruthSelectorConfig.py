# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory


def QuirkTruthCandidateSelectorCfg(flags, name="QuirkTruthCandidateSelector",
                                   **kwargs):
    """Assignment of space points to the two quirks from truth information."""
    acc = ComponentAccumulator()
    acc.setPrivateTools(
        CompFactory.DerivationFramework.QuirkTruthCandidateSelector(
            name, **kwargs))
    return acc
