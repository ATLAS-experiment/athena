# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

"""Configuration of the egamma tracking components with ACTS (ActsEgammaTracking)"""

from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator


def ActsEgammaExtrapolationToolsCfg(flags, name="ActsEgammaExtrapolationTools", **kwargs):
    """Direct track extrapolation to the calorimeter samplings of the ACTS tracking geometry,
    for the egamma track-cluster matching"""
    assert flags.Acts.TrackingGeometry.UseBlueprint, "Needs the calorimeter in the ACTS tracking geometry"
    assert flags.Detector.GeometryCalo, "Calorimeter must be enabled"

    acc = ComponentAccumulator()
    from MagFieldServices.MagFieldServicesConfig import AtlasFieldCacheCondAlgCfg
    acc.merge(AtlasFieldCacheCondAlgCfg(flags))
    from ActsAlignmentAlgs.AlignmentAlgsConfig import ActsGeometryContextAlgCfg
    acc.merge(ActsGeometryContextAlgCfg(flags))
    from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg
    acc.merge(ActsTrackingGeometrySvcCfg(flags))

    acc.setPrivateTools(CompFactory.ActsTrk.EgammaExtrapolationTools(name, **kwargs))
    return acc


def ActsEgammaTrackMatchBuilderCfg(flags, name="ActsEgammaTrackMatchBuilder", **kwargs):
    """Track-cluster matching of the egamma candidates (ACTS version of EMTrackMatchBuilder),
    for egammaRecBuilder, electronSuperClusterBuilder and egammaForwardBuilder"""
    acc = ComponentAccumulator()

    if "ExtrapolationTool" not in kwargs:
        kwargs["ExtrapolationTool"] = acc.popToolsAndMerge(
            ActsEgammaExtrapolationToolsCfg(flags)
        )

    kwargs.setdefault("TrackParticlesName",
                      flags.Egamma.Keys.Output.GSFTrackParticles)
    # candidate match is done in 2 times this  so +- 0.2
    kwargs.setdefault("broadDeltaEta", 0.1)
    # candidate match is done in 2 times this  so +- 0.3
    kwargs.setdefault("broadDeltaPhi", 0.15)
    kwargs.setdefault("useCandidateMatch", True)
    kwargs.setdefault("useScoring", True)
    kwargs.setdefault("SecondPassRescale", True)
    kwargs.setdefault("UseRescaleMetric", True)

    acc.setPrivateTools(CompFactory.ActsTrk.EgammaTrackMatchBuilder(name, **kwargs))
    return acc


def ActsEgammaSelectedTrackCopyCfg(flags, name="ActsEgammaSelectedTrackCopy", **kwargs):
    """Selection of the tracks to be GSF refitted (ACTS version of egammaSelectedTrackCopy)"""
    acc = ComponentAccumulator()

    assert flags.Detector.GeometryITk

    if "egammaCaloClusterSelector" not in kwargs:
        from egammaCaloTools.egammaCaloToolsConfig import (
            egammaCaloClusterSelectorGSFCfg,
        )

        kwargs["egammaCaloClusterSelector"] = acc.popToolsAndMerge(
            egammaCaloClusterSelectorGSFCfg(flags)
        )

    if "ExtrapolationTool" not in kwargs:
        kwargs["ExtrapolationTool"] = acc.popToolsAndMerge(
            ActsEgammaExtrapolationToolsCfg(flags)
        )

    kwargs.setdefault("ClusterContainerName",
                      flags.Egamma.Keys.Internal.EgammaTopoClusters)
    kwargs.setdefault("TrackParticleContainerName",
                      flags.Egamma.Keys.Input.TrackParticles)
    kwargs.setdefault("OutputTrkPartContainerName",
                      flags.Egamma.Keys.Output.TrkPartContainerName)

    if flags.Reco.EnableHGTDExtension:
        kwargs.setdefault("TrackParticleTimeDecoration",
                          flags.Egamma.Keys.Input.TrackParticles+".time")

    doForward = flags.Egamma.doForward
    kwargs.setdefault("doFwdTracks", doForward)
    if doForward:
        kwargs.setdefault("FwdClusterContainerName",
                          flags.Egamma.Keys.Internal.ForwardTopoClusters)

    kwargs.setdefault(
        "ExtraInputs",
        [
            (
                "InDetDD::SiDetectorElementCollection",
                "ConditionStore+ITkPixelDetectorElementCollection",
            ),
            (
                "InDetDD::SiDetectorElementCollection",
                "ConditionStore+ITkStripDetectorElementCollection",
            ),
        ],
    )

    acc.addEventAlgo(CompFactory.ActsTrk.EgammaSelectedTrackCopy(name, **kwargs))
    return acc
