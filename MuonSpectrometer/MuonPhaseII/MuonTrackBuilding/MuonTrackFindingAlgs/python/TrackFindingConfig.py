# Copyright (C) 2002-2024 CERN for the benefit of the ATLAS collaboration
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory


def SegmentSelectorCfg(flags, name="SegmentSelectionTool", **kwargs):
    result = ComponentAccumulator()
    the_tool = CompFactory.MuonR4.SegmentSelectionTool(name, **kwargs)
    result.setPrivateTools(the_tool)
    return result


def MSExtrapolatorCfg(flags, name="MsExtrapolationTool", **kwargs):
    kwargs.setdefault("MaxSteps", 10000)
    kwargs.setdefault("InteractionEloss", flags.Acts.TrackingGeometry.MuonPassiveMaterial)
    kwargs.setdefault("InteractionMultiScatering", flags.Acts.TrackingGeometry.MuonPassiveMaterial)
    from ActsConfig.ActsGeometryConfig import ActsExtrapolationToolCfg
    return ActsExtrapolationToolCfg(flags, name, **kwargs)


def MSTrackFitterCfg(flags, name="MSTrackFitTool", **kwargs):
    result = ComponentAccumulator()
    from ActsConfig.ActsTrackFittingConfig import ActsFitterCfg
    from MuonSpacePointCalibrator.CalibrationConfig import MuonSpacePointCalibratorCfg, \
                                                          TruthSpacePointCalibratorCfg
    from ActsConfig.ActsConfigFlags import TrackFitterType
    if False and flags.Input.isMC:
        kwargs.setdefault("MuonCalibrationTool", result.popToolsAndMerge(TruthSpacePointCalibratorCfg(flags)))
    kwargs.setdefault("MuonCalibrationTool", result.popToolsAndMerge(MuonSpacePointCalibratorCfg(flags)))
   
    if flags.Muon.TrackFitterType == TrackFitterType.GlobalChiSquareFitter:
        kwargs.setdefault("doScattering", flags.Acts.TrackingGeometry.MuonPassiveMaterial)
        kwargs.setdefault("doEnergyLoss",  flags.Acts.TrackingGeometry.MuonPassiveMaterial)
        kwargs.setdefault("maxSteps", 100000)
        kwargs.setdefault("maxSurfaces", 10000000)
        kwargs.setdefault("nIterMax", 30)
        kwargs.setdefault("SummaryTool", result.popToolsAndMerge(TrackSummaryToolCfg(flags)))
        the_tool = CompFactory.MuonR4.FitterTool(name, **kwargs)
        result.setPrivateTools(the_tool)
    elif flags.Muon.TrackFitterType == TrackFitterType.KalmanFitter:
        kwargs.setdefault("UseDirectNavigation", False)
        kwargs.setdefault("fitterKind", flags.Muon.TrackFitterType)
        fitTool = result.popToolsAndMerge(ActsFitterCfg(flags, name=name, **kwargs))
        result.setPrivateTools(fitTool)
    return result

def TrackSummaryToolCfg(flags, name="MuonTrackSummaryTool", **kwargs) :
    result = ComponentAccumulator()
    theTool = CompFactory.MuonR4.TrackSummaryTool(name, **kwargs)
    result.setPrivateTools(theTool)
    return result

def TrackSummaryLockCfg(flags,inContainer="", fillHoles = True, fillOutliers = True, **kwargs):
    
    summaryDecors = [ "innerSmallHits", "innerLargeHits", 
                     "middleSmallHits", "middleLargeHits", 
                     "outerSmallHits", "outerLargeHits", 
                     "extendedSmallHits", "extendedLargeHits",  
                     "innerTriggerEtaHits", "innerTriggerPhiHits", 
                     "middleTriggerEtaHits", "middleTriggerPhiHits", 
                     "outerTriggerEtaHits", "outerTriggerPhiHits"]
    if fillHoles: 
        summaryDecors +=["innerSmallHoles", "innerLargeHoles", 
                         "middleSmallHoles", "middleLargeHoles", 
                         "outerSmallHoles", "outerLargeHoles",
                         "extendedSmallHoles", "extendedLargeHoles",
                         "innerTriggerEtaHoles", "innerTriggerPhiHoles", 
                         "middleTriggerEtaHoles", "middleTriggerPhiHoles", 
                         "outerTriggerEtaHoles", "outerTriggerPhiHoles" ]
    if fillOutliers: 
        summaryDecors += ["innerClosePrecisionHits", "middleClosePrecisionHits", 
                           "outerClosePrecisionHits", "extendedClosePrecisionHits"]

    
    result = ComponentAccumulator()
    kwargs.setdefault("Decorations", [f"{inContainer}.{decor}" for decor in summaryDecors])                
    the_alg= CompFactory.DerivationFramework.LockDecorations(name=f"MuonTrackSummaryLockAlg_{inContainer}", **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result


def TruthTrackSeedingToolCfg(flags, name = "TruthTrackSeedingTool", **kwargs):
    result = ComponentAccumulator()
    the_tool = CompFactory.MuonR4.TruthTrackSeederTool(name, **kwargs)
    result.setPrivateTools(the_tool)
    return result

def MsTrackSeedingToolCfg(flags, name="MsTrackSeedingTool", **kwargs):
    result = ComponentAccumulator()
    from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg
    result.merge(ActsTrackingGeometrySvcCfg(flags))

    # beam spot of the momentum estimate (empty key: not used)
    kwargs.setdefault("qpBeamSpotKey", "BeamSpotMeasurements")
    if kwargs["qpBeamSpotKey"] != "":
        from MuonCombinedAlgsR4.MuonCombinedAlgsConfigR4 import BeamSpotPreparatorAlgCfg
        result.merge(BeamSpotPreparatorAlgCfg(flags, WriteKey=kwargs["qpBeamSpotKey"]))

    kwargs.setdefault("SegmentSelectionTool", result.popToolsAndMerge(SegmentSelectorCfg(flags)))
    the_tool = CompFactory.MuonR4.MsTrackSeederTool(name, **kwargs)
    result.setPrivateTools(the_tool)
    return result

def MSTrackFinderAlgCfg(flags, name="MSTrackFinderAlg", **kwargs):
    result = ComponentAccumulator()
    if not flags.Acts.TrackingGeometry.UseBlueprint:
        raise RuntimeError("Cannot setup the track finding alg with Gen 1 geometry")
    from MagFieldServices.MagFieldServicesConfig import AtlasFieldCacheCondAlgCfg
    result.merge(AtlasFieldCacheCondAlgCfg(flags))
    if False and flags.Input.isMC:
        kwargs.setdefault("SeedingTool", result.popToolsAndMerge(TruthTrackSeedingToolCfg(flags)))
    kwargs.setdefault("SeedingTool", result.popToolsAndMerge(MsTrackSeedingToolCfg(flags)))
    kwargs.setdefault("FittingTool", result.popToolsAndMerge(MSTrackFitterCfg(flags)))       
    from MuonSpacePointCalibrator.CalibrationConfig import MuonSpacePointCalibratorCfg
    kwargs.setdefault("Calibrator", result.popToolsAndMerge(MuonSpacePointCalibratorCfg(flags)))
    kwargs.setdefault("SummaryTool", result.popToolsAndMerge(TrackSummaryToolCfg(flags)))
    kwargs.setdefault("expressAtMsEntrance",  flags.Muon.expressMsTrackAtEntrance)
    kwargs.setdefault("ExtrapolationTool", result.popToolsAndMerge(MSExtrapolatorCfg(flags)))
    the_alg = CompFactory.MuonR4.MsTrackFindingAlg(name, **kwargs)
    result.addEventAlgo(the_alg, primary = True)
    return result


def MlMsTrackFinderAlgCfg(flags, name="MSTrackFinderAlg", **kwargs):
    """Track finding with the GNN track regressor (MuonR4::MlMsTrackFindingAlg): the ML seeds that pass the cuts on
    the regressor's prediction become the tracks, with the regressed parameters. Same outputs as MSTrackFinderAlgCfg,
    which it replaces. The caller passes the SeedingTool (the ML seeder) and the RegressorTool
    (MuonInference.InferenceConfig.TrackGraphRegressorToolCfg, with SigmaOutputName for models with an
    uncertainty head). The default cuts are the working point tuned on Z->mumu at mu=200 with the v4 regressor
    (Inference_EdgeClassifier/test_trackregressor). Refit (on by default) refits the accepted tracks with the track
    fit of MSTrackFinderAlgCfg: the fitted track replaces the regressed one if the fit converges, keeps its stations
    and its q/p is within RefitMaxPull = 2 sigma(q/p) of the regressed one. It changes only the track parameters, not
    which tracks are made, and gives the pT resolution of the fit. Refit=False keeps the regressed parameters."""
    result = ComponentAccumulator()
    if not flags.Acts.TrackingGeometry.UseBlueprint:
        raise RuntimeError("Cannot setup the track finding alg with Gen 1 geometry")
    for required in ("SeedingTool", "RegressorTool"):
        if required not in kwargs:
            raise ValueError(f"MlMsTrackFinderAlgCfg needs {required}")
    from MagFieldServices.MagFieldServicesConfig import AtlasFieldCacheCondAlgCfg
    result.merge(AtlasFieldCacheCondAlgCfg(flags))
    from ActsConfig.ActsGeometryConfig import ActsTrackingGeometrySvcCfg
    result.merge(ActsTrackingGeometrySvcCfg(flags))
    kwargs.setdefault("SummaryTool", result.popToolsAndMerge(TrackSummaryToolCfg(flags)))
    kwargs.setdefault("expressAtMsEntrance", flags.Muon.expressMsTrackAtEntrance)
    kwargs.setdefault("ExtrapolationTool", result.popToolsAndMerge(MSExtrapolatorCfg(flags)))
    # quality cuts on the regressor's prediction (working point). One selection for every seed, from its own
    # predicted pT: above 20 GeV the eta window is 0.05; below, it opens as 1 GeV / pT, and MinPt 3 GeV keeps the
    # 5-8 GeV muons, which reach the spectrometer with 2-5 GeV
    kwargs.setdefault("MinPt", 3.)                    # GeV, at the seed's front segment
    kwargs.setdefault("MaxDeltaEta", 0.05)            # |eta(pred) - eta(innermost segment)| < max(0.05,
    kwargs.setdefault("DeltaEtaPtScale", 1.)          #   1 GeV / pT(pred))
    kwargs.setdefault("MaxRelSigmaQOverP", 1.)        # sigma(q/p) / |q/p|
    kwargs.setdefault("FallbackMinPt", 10.)           # GeV, seeds without start parameters from the seeding tool
    kwargs.setdefault("MaxSharedHitFraction", 0.5)
    kwargs.setdefault("RemoveDuplicates", True)       # same charge, |deta| < 0.1, |dphi| < 0.25
    kwargs.setdefault("UseRegressedDirection", True)  # track pT = regressed pT
    kwargs.setdefault("Refit", True)
    if kwargs["Refit"]:
        # refit of the accepted tracks: the fit and the calibration of MSTrackFinderAlgCfg. The fitted track is used
        # if its q/p is within 2 sigma(q/p) of the regressed one: keeps the regressor's tails and charge
        kwargs.setdefault("RefitMaxPull", 2.)
        kwargs.setdefault("FittingTool", result.popToolsAndMerge(MSTrackFitterCfg(flags)))
        from MuonSpacePointCalibrator.CalibrationConfig import MuonSpacePointCalibratorCfg
        kwargs.setdefault("Calibrator", result.popToolsAndMerge(MuonSpacePointCalibratorCfg(flags)))
    result.addEventAlgo(CompFactory.MuonR4.MlMsTrackFindingAlg(name, **kwargs))
    return result


def StandaloneTrackPartCnvCfg(flags, name="MuonMsTrackParticleCnvR4", **kwargs):
    from ActsConfig.ActsEventCnvConfig import ActsTrackToTrackParticleCnvAlgCfg
    kwargs.setdefault("BeamSpotKey", "")
    kwargs.setdefault("VertexContainerKey", "")
    kwargs.setdefault("ACTSTracksLocation" ,["MuonMsTracks"])
    kwargs.setdefault("TrackParticlesOutKey", "MuonMsTrackParticles")
    kwargs.setdefault("PerigeeExpression", "DontRecalculate")
    return ActsTrackToTrackParticleCnvAlgCfg(flags, name=name, **kwargs)

def MuonActsToTrkConvCfg(flags, name="MuonActsToTrkConverterAlg", **kwargs):
    result = ComponentAccumulator()
    kwargs.setdefault('TrackParticles', "MuonMsTrackParticles")
    kwargs.setdefault('OutTrackContainer', 'MsTracksTrkCnv')
    from ActsConfig.ActsEventCnvConfig import xAODtoTrkConverterAlgCfg
    result.merge(xAODtoTrkConverterAlgCfg(flags, name=name, 
                                          setupMuon = True, setupITk=False, **kwargs))
    return result 


