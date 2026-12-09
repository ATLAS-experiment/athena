# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# ==============================================================================
# Provides configs for the tools used for decorating merged-electron-related
# variables to the DAODs
# ==============================================================================

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

# Merged electron details decorator


def MergedElectronDetailsDecoratorCfg(flags, name, **kwargs):
    """Configure the track particle merger tool"""
    acc = ComponentAccumulator()

    if "EMExtrapolationTool" not in kwargs:
        from egammaTrackTools.egammaTrackToolsConfig import EMExtrapolationToolsCfg
        kwargs.setdefault("EMExtrapolationTool", acc.addPublicTool(acc.popToolsAndMerge(
            EMExtrapolationToolsCfg(flags,
                                    name="egammaExtrapolationTool",
                                    NarrowDeltaEta=0.5,
                                    NarrowDeltaPhi=0.5)
        )))

    if "VertexFitterTool" not in kwargs:
        from TrkConfig.AtlasExtrapolatorConfig import AtlasExtrapolatorCfg
        from TrkConfig.TrkVKalVrtFitterConfig import TrkVKalVrtFitterCfg
        kwargs.setdefault("VertexFitterTool", acc.addPublicTool(acc.popToolsAndMerge(
            TrkVKalVrtFitterCfg(flags,
                                Extrapolator=acc.popToolsAndMerge(AtlasExtrapolatorCfg(flags)))
        )))

    if "V0Tools" not in kwargs:
        from TrkConfig.TrkVertexAnalysisUtilsConfig import V0ToolsCfg
        kwargs.setdefault("V0Tools", acc.addPublicTool(acc.popToolsAndMerge(
            V0ToolsCfg(flags,
                       name=name + "_V0Tools")
        )))

    acc.addPublicTool(CompFactory.DerivationFramework.MergedElectronDetailsDecorator(name, **kwargs),
                      primary=True)

    return acc
