# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

def ActsAnalogueClusteringToolBaseCfg(flags,
                               name: str='ActsAnalogueClusteringTool',
                               ClusteringToolType=CompFactory.ActsTrk.ITkAnalogueClusteringTool,
                               **kwargs) -> ComponentAccumulator:

    if not flags.Detector.GeometryITk:
        raise Exception("Acts Analogue Clustering calibration only supports ITk!")

    acc = ComponentAccumulator()

    from PixelConditionsAlgorithms.ITkPixelConditionsConfig import ITkPixelOfflineCalibCondAlgCfg
    acc.merge(ITkPixelOfflineCalibCondAlgCfg(flags))

    kwargs.setdefault("PerformCovarianceCalibration", flags.Acts.OnTrackCalibration.performCovarianceCalibration)
    kwargs.setdefault("PixelOfflineCalibData", "ITkPixelOfflineCalibData")

    if 'PixelLorentzAngleTool' not in kwargs:
        from SiLorentzAngleTool.ITkPixelLorentzAngleConfig import ITkPixelLorentzAngleToolCfg
        kwargs.setdefault("PixelLorentzAngleTool", acc.popToolsAndMerge(ITkPixelLorentzAngleToolCfg(flags)))

    acc.setPrivateTools(ClusteringToolType(name, **kwargs))
    return acc

def ActsAnalogueClusteringToolCfg(flags,
                                  name: str='ActsAnalogueClusteringTool',
                                  **kwargs) :
    return ActsAnalogueClusteringToolBaseCfg(flags,
                                             name,
                                             CompFactory.ActsTrk.ITkAnalogueClusteringTool,
                                             **kwargs)

def ActsNNClusteringToolCfg(flags,
                            name: str='ActsNNClusteringTool',
                            **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    from AthOnnxComps.OnnxRuntimeSvcConfig import OnnxRuntimeSvcCfg
    acc.merge(OnnxRuntimeSvcCfg(flags))
    acc.addCondAlgo(CompFactory.InDet.PixelClusterNNCondAlg(
        Version=flags.Acts.PixelNNCalibrationVersion,
        ModelPaths=[flags.Acts.PixelNNCalibrationModelsFolder + model + '.onnx'
                    for model in ('number', 'pos1', 'pos2', 'pos3')]))
    kwargs.setdefault("minClusterChargeForNN", 15000.0)
    tools = acc.popToolsAndMerge(ActsAnalogueClusteringToolBaseCfg(flags,
                                                                   name,
                                                                   CompFactory.ActsTrk.ITkNNClusterCalibratorTool,
                                                                   **kwargs))
    acc.setPrivateTools(tools)
    return acc

def ActsTruthClusterSplittingCalibrationToolCfg(flags, name='ActsTruthClusterSplittingCalibrationTool', **kwargs):
    acc = ComponentAccumulator()

    if 'PixelLorentzAngleTool' not in kwargs:
        from SiLorentzAngleTool.ITkPixelLorentzAngleConfig import ITkPixelLorentzAngleToolCfg
        kwargs.setdefault("PixelLorentzAngleTool", acc.popToolsAndMerge(ITkPixelLorentzAngleToolCfg(flags)))

    if 'TruthSelectionTool' not in kwargs:
        from InDetPhysValMonitoring.InDetPhysValMonitoringConfig import InDetRttTruthSelectionToolCfg
        kwargs.setdefault("TruthSelectionTool", acc.popToolsAndMerge(InDetRttTruthSelectionToolCfg(flags)))

    acc.setPrivateTools(CompFactory.ActsTrk.ITkTruthClusterSplittingTool(name, **kwargs))
    return acc

def ActsPixelBoxCalibrationToolCfg(flags, name: str='ActsPixelBoxCalibrationTool', **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    acc.setPrivateTools(CompFactory.ActsTrk.PixelBoxCalibrationTool(name, **kwargs))
    return acc

def ActsStripBoxCalibrationToolCfg(flags, name: str='ActsStripBoxCalibrationTool', **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    acc.setPrivateTools(CompFactory.ActsTrk.StripBoxCalibrationTool(name, **kwargs))
    return acc

def ActsPixelCalibrationToolCfg(flags, strategy, **kwargs) -> ComponentAccumulator:
    """Pixel calibrator of the given PixelCalibrationStrategy"""
    from ActsConfig.ActsConfigFlags import PixelCalibrationStrategy
    if strategy in (PixelCalibrationStrategy.SingleCell, PixelCalibrationStrategy.Broad):
        kwargs.setdefault("BroadErrors", strategy is PixelCalibrationStrategy.Broad)
        return ActsPixelBoxCalibrationToolCfg(flags, **kwargs)
    if strategy is PixelCalibrationStrategy.AnalogueClustering:
        return ActsAnalogueClusteringToolCfg(flags, **kwargs)
    if strategy is PixelCalibrationStrategy.NNClustering:
        return ActsNNClusteringToolCfg(flags, **kwargs)
    if strategy is PixelCalibrationStrategy.TruthClusterSplitting:
        return ActsTruthClusterSplittingCalibrationToolCfg(flags, **kwargs)
    raise RuntimeError(f"No pixel calibration tool for calibration strategy {strategy}")

def ActsStripCalibrationToolCfg(flags, strategy, **kwargs) -> ComponentAccumulator:
    """Strip calibrator of the given StripCalibrationStrategy"""
    from ActsConfig.ActsConfigFlags import StripCalibrationStrategy
    if strategy in (StripCalibrationStrategy.SingleCell, StripCalibrationStrategy.Broad):
        kwargs.setdefault("BroadErrors", strategy is StripCalibrationStrategy.Broad)
        return ActsStripBoxCalibrationToolCfg(flags, **kwargs)
    raise RuntimeError(f"No strip calibration tool for calibration strategy {strategy}")

def setTrackFindingCalibrators(flags, acc, kwargs) -> None:
    """Set the pre- and post-selection calibrators of the track finding from the flags"""
    for prop, strategy, toolCfg in (
            ("PixelPreSelectionCalibrator", flags.Acts.PixelPreSelectionCalibration, ActsPixelCalibrationToolCfg),
            ("PixelPostSelectionCalibrator", flags.Acts.PixelPostSelectionCalibration, ActsPixelCalibrationToolCfg),
            ("StripPreSelectionCalibrator", flags.Acts.StripPreSelectionCalibration, ActsStripCalibrationToolCfg),
            ("StripPostSelectionCalibrator", flags.Acts.StripPostSelectionCalibration, ActsStripCalibrationToolCfg)):
        if prop not in kwargs and strategy.value != "Uncalibrated":
            kwargs[prop] = acc.popToolsAndMerge(toolCfg(flags, strategy, name=f"Acts{prop}"))
