# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Configuration of the truth based quirk candidate selector.

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory


def QuirkTruthCandidateSelectorCfg(flags, name="QuirkTruthCandidateSelector",
                                   **kwargs):
    """Assignment of space points to the two quirks from truth information."""
    acc = ComponentAccumulator()
    # Run 3 space point keys. The legacy InDet::SiSpacePointContainer and the
    # xAOD container share these keys with different CLIDs, so the type of the
    # handle selects the xAOD container.
    kwargs.setdefault("SpacePointKeys", ["PixelSpacePoints", "SCT_SpacePoints"])
    acc.setPrivateTools(
        CompFactory.DerivationFramework.QuirkTruthCandidateSelector(
            name, **kwargs))
    return acc
