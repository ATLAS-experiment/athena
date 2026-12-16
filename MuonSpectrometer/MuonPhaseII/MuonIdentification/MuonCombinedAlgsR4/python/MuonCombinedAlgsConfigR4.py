# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory


def BeamSpotPreparatorAlgCfg(flags, name="MuonBeamSpotPreparator", **kwargs):
    result = ComponentAccumulator()
    from BeamSpotConditions.BeamSpotConditionsConfig import BeamSpotCondAlgCfg
    result.merge(BeamSpotCondAlgCfg(flags))
    from MagFieldServices.MagFieldServicesConfig import AtlasFieldCacheCondAlgCfg
    result.merge(AtlasFieldCacheCondAlgCfg(flags))
    the_alg = CompFactory.MuonCombinedR4.BeamSpotPreparatorAlg(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result

def MuidSaTagMakerAlgCfg(flags, name="MuonMuidTagSaAlg", **kwargs):
    result = ComponentAccumulator()
    kwargs.setdefault("ExtrapolateToIP", flags.Muon.buildMETrack )
    kwargs.setdefault("RefitWithBeamSpot", flags.Muon.buildMETrack )
    kwargs.setdefault("CombinedTags", "MuonTagsMuidCo")
    from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg
    result.merge(ActsTrackingGeometrySvcCfg(flags))
    if kwargs["ExtrapolateToIP"]:
        from MuonTrackFindingAlgs.TrackFindingConfig import MSTrackFitterCfg, MSExtrapolatorCfg
        kwargs.setdefault("FittingTool", result.popToolsAndMerge(MSTrackFitterCfg(flags)))
        kwargs.setdefault("ExtrapolationTool", result.popToolsAndMerge(MSExtrapolatorCfg(flags)))
        from ActsConfig.ActsEventCnvConfig import ActsTrackToTrackParticleCnvToolCfg
        kwargs.setdefault("TrackToTrackParticleCnvTool", 
            result.popToolsAndMerge(ActsTrackToTrackParticleCnvToolCfg(flags)))

    the_alg = CompFactory.MuonCombinedR4.StandaloneMuonTagAlg(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result

def MuonCombinedStacoAlgCfg(flags, name="MuonCombinedStacoAlgR4", **kwargs ):
    result = ComponentAccumulator()
    the_alg = CompFactory.MuonCombinedR4.CombinedStacoAlg(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result

def LRT_MuonCombinedStacoAlgCfg(flags, name="MuonCombinedStacoAlgR4_LRT", **kwargs ):
    kwargs.setdefault("IdTrkKey", "MuonInDetCandidatesLRT")
    kwargs.setdefault("writeKey","MuonTagsSTACOLRT")
    kwargs.setdefault("writeTrkKey","MuonSTACOTrackParticlesLRT")
    return MuonCombinedStacoAlgCfg(flags, name, **kwargs)

def MuonCombinedFitAlgCfg(flags, name="MuonCombinedFitAlg", **kwargs):
    result = ComponentAccumulator()
    ### Protection, the ME track should not be built it in the trigger ...
    if flags.Muon.MuonTrigger and kwargs.get("fitMETracks", False):
        raise RuntimeError("fitMETracks=True is not supported in the trigger (Muon.MuonTrigger is set)")
    kwargs.setdefault("fitMETracks", flags.Muon.buildMETrack and not flags.Muon.MuonTrigger)
    from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg
    result.merge(ActsTrackingGeometrySvcCfg(flags))
    from MuonTrackFindingAlgs.TrackFindingConfig import MSTrackFitterCfg, MSExtrapolatorCfg
    kwargs.setdefault("FittingTool", result.popToolsAndMerge(MSTrackFitterCfg(flags)))
    kwargs.setdefault("ExtrapolationTool", result.popToolsAndMerge(MSExtrapolatorCfg(flags)))
    from ActsConfig.ActsEventCnvConfig import ActsTrackToTrackParticleCnvToolCfg
    kwargs.setdefault("TrackToTrackParticleCnvTool",  result.popToolsAndMerge(ActsTrackToTrackParticleCnvToolCfg(flags)))
    the_alg = CompFactory.MuonCombinedR4.CombinedFitAlg(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result

def LRT_MuonCombinedFitAlgCfg(flags, name = "LRT_MuonCombinedFitAlg", **kwargs):
    kwargs.setdefault("StacoKey", "MuonTagsSTACOLRT")
    kwargs.setdefault("MuonTagKey", "MuonTagsMuidCoLRT")
    kwargs.setdefault("CombinedParticleKey", "MuonCmbTrackParticlesLRT")
    kwargs.setdefault("MeParticleKey", "MuonMeTrackParticlesLRT")
    kwargs.setdefault("CombinedTrackKey", "MuonCmbTracksLRT")
    kwargs.setdefault("MeTrackKey", "MuonMeTracksLRT")
    return MuonCombinedFitAlgCfg(flags, name = name, **kwargs)

def MuonInsideOutCombinedFitAlgCfg(flags, name="MuonInsideOutCombinedFitAlg", **kwargs):
    """Inside-out (MuGirl-like) combined fit: refits the ID track together with the
       measurements of the segments tagged by the SegmentTaggingAlg."""
    result = ComponentAccumulator()
    from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg
    result.merge(ActsTrackingGeometrySvcCfg(flags))
    from MuonTrackFindingAlgs.TrackFindingConfig import MSTrackFitterCfg, TrackSummaryToolCfg
    from ActsConfig.ActsConfigFlags import TrackFitterType
    fitterArgs = {}
    if flags.Muon.TrackFitterType == TrackFitterType.GlobalChiSquareFitter:
        ### Segment-tagged candidates frequently have a single MS station. The default MS fitter
        ### aborts such fits, which is what we explicitly want to recover here.
        fitterArgs["abortOnSingleStation"] = False
    kwargs.setdefault("FittingTool", result.popToolsAndMerge(MSTrackFitterCfg(flags, name="MSInsideOutFitTool",
                                                                                **fitterArgs)))
    from MuonSpacePointCalibrator.CalibrationConfig import MuonSpacePointCalibratorCfg
    kwargs.setdefault("Calibrator", result.popToolsAndMerge(MuonSpacePointCalibratorCfg(flags)))
    kwargs.setdefault("SummaryTool", result.popToolsAndMerge(TrackSummaryToolCfg(flags)))
    from ActsConfig.ActsEventCnvConfig import ActsTrackToTrackParticleCnvToolCfg
    kwargs.setdefault("TrackToTrackParticleCnvTool", result.popToolsAndMerge(ActsTrackToTrackParticleCnvToolCfg(flags)))
    the_alg = CompFactory.MuonCombinedR4.InsideOutCombinedFitAlg(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result

def LRT_MuonInsideOutCombinedFitAlgCfg(flags, name="LRT_MuonInsideOutCombinedFitAlg", **kwargs):
    """Inside-out combined fit of the large-radius ID tracks tagged by the LRT SegmentTaggingAlg."""
    from AthenaCommon.SystemOfUnits import GeV
    kwargs.setdefault("SegmentTagKey", "SegmentTagsLRT")
    kwargs.setdefault("MuonTagKey", "MuonTagsMuGirlLRT")
    kwargs.setdefault("CombinedParticleKey", "MuonInsideOutTrackParticlesLRT")
    kwargs.setdefault("CombinedTrackKey", "MuonInsideOutTracksLRT")
    ### Fake candidates accumulate just above the 2.5 GeV threshold of the ID track selection
    kwargs.setdefault("minPt", 3.*GeV)
    ### The q/p pull requirement removes more correct candidates than fakes: switch it off (value <= 0)
    kwargs.setdefault("maxQoverPPull", -1.)
    ### Nearly all fakes are tagged in one station: loosen the chi2 requirement for two or more tagged stations only
    kwargs.setdefault("maxFitChi2OverNdofMultiStation", 30.)
    return MuonInsideOutCombinedFitAlgCfg(flags, name = name, **kwargs)

def MuonInDetTrackSelectionAlgCfg(flags, name="MuonCombinedInDetCandidateAlgR4", **kwargs):
    result = ComponentAccumulator()
    if not flags.Acts.TrackingGeometry.UseBlueprint:
        raise RuntimeError("Cannot setup the InDet Candidate selection with Gen 1 geometry")
    from MuonTrackFindingAlgs.TrackFindingConfig import MSExtrapolatorCfg
    kwargs.setdefault("ExtrapolationTool", result.popToolsAndMerge(MSExtrapolatorCfg(flags)))
    from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg
    result.merge(ActsTrackingGeometrySvcCfg(flags))
    kwargs.setdefault("matchTracksOnSameSurface",  flags.Muon.expressMsTrackAtEntrance)
    the_alg = CompFactory.MuonCombinedR4.InDetTrackSelectionAlg(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result

def LRT_MuonInDetTrackSelectionAlgCfg(flags, name="MuonCombinedInDetCandidateAlgR4_LRT", **kwargs):
    kwargs.setdefault("IdTrackKey", "InDetLargeD0TrackParticles")
    kwargs.setdefault("writeKey", "MuonInDetCandidatesLRT")
    return MuonInDetTrackSelectionAlgCfg(flags, name, **kwargs) 

def MuonSegmentTaggingAlgCfg(flags, name="MuonCombinedSegmentTaggingAlgR4", **kwargs):
    result = ComponentAccumulator()
    from MuonTrackFindingAlgs.TrackFindingConfig import MSExtrapolatorCfg
    kwargs.setdefault("ExtrapolationTool", result.popToolsAndMerge(MSExtrapolatorCfg(flags)))
    kwargs.setdefault("CombinedTags", "MuonTagsMuidCo")
    the_alg = CompFactory.MuonCombinedR4.SegmentTaggingAlg(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result

def LRT_MuonSegmentTaggingAlgCfg(flags, name="MuonCombinedSegmentTaggingAlgR4_LRT", **kwargs):
    kwargs.setdefault("IdTrackKey", "MuonInDetCandidatesLRT")
    kwargs.setdefault("writeKey", "SegmentTagsLRT")
    kwargs.setdefault("CombinedTags", "MuonTagsMuidCoLRT") 
    return MuonSegmentTaggingAlgCfg(flags, name, **kwargs)

def MuonCreatorAlgCfg(flags, name="MuonCreatorAlgR4", **kwargs):
    result = ComponentAccumulator()
    from MuonSelectorTools.MuonSelectorToolsConfig import MuonLoosenedNonCalibratedSelectionToolCfg
    kwargs.setdefault("SelectionTool", result.popToolsAndMerge(MuonLoosenedNonCalibratedSelectionToolCfg(flags)))
    from MuonTrackFindingAlgs.TrackFindingConfig import TrackSummaryToolCfg
    kwargs.setdefault("TrackSummaryTool", result.popToolsAndMerge(TrackSummaryToolCfg(flags)))
    if not flags.Detector.EnableCalo or flags.Muon.MuonTrigger:
        kwargs.setdefault("UseCaloCells", False)
        kwargs.setdefault("ClusterContainerName", "")
    kwargs.setdefault("CaloClusterCellLinkName", kwargs.get("ClusterContainerName", "MuonClusterCollection") + "_links")
    the_alg = CompFactory.MuonCombinedR4.MuonCreatorAlg(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result

def MuonPrecisionLayerDecorAlgCfg(flags, name="MuonPrecisionLayerDecorAlgR4", **kwargs):
    """Decorates the muons with numberOfPrecisionLayers, numberOfPrecisionHoleLayers &
       isSmallGoodSectors evaluated from the persisted hit summary. Must run after the muon
       container is created."""
    result = ComponentAccumulator()
    the_alg = CompFactory.MuonCombinedR4.PrecisionLayerDecorAlg(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result
