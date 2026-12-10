# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

def MuonSpacePointCalibratorCfg(flags,name="MuonSpacePointCalibrator", **kwargs):
    result = ComponentAccumulator()
    if flags.Detector.GeometryMDT: 
        from MuonConfig.MuonCalibrationConfig import MdtCalibrationToolCfg
        kwargs.setdefault("MdtCalibrationTool", result.popToolsAndMerge(MdtCalibrationToolCfg(flags)))
    if flags.Detector.GeometryMM:
        from MuonConfig.MuonCalibrationConfig import NSWCalibToolCfg
        kwargs.setdefault("NSWCalibTool", result.popToolsAndMerge(NSWCalibToolCfg(flags)))
        from MuonConfig.MuonRecToolsConfig import SimpleMMClusterBuilderToolCfg
        kwargs.setdefault("MMClusterBuilder", result.popToolsAndMerge(SimpleMMClusterBuilderToolCfg(flags)))

    the_tool = CompFactory.MuonR4.SpacePointCalibrator(name, **kwargs)
    result.setPrivateTools(the_tool)
    return result

def TruthSpacePointCalibratorCfg(flags, name="TruthSpacePointCalibrator", **kwargs):
    result = ComponentAccumulator()
    from MuonConfig.MuonDataPrepConfig import PrimaryMeasContNamesCfg
    kwargs.setdefault("prdContainers", PrimaryMeasContNamesCfg(flags))
    the_tool = CompFactory.MuonR4.TruthCalibrator(name=name, **kwargs)
    result.setPrivateTools(the_tool)
    return result

def MuonCalibratorCfg(flags, 
                      doTruthCalib = False,
                      doTrackFitting = False,
                                 **kwargs):
    if doTruthCalib:
        return TruthSpacePointCalibratorCfg(flags, **kwargs)
    if not doTrackFitting:
        return MuonSpacePointCalibratorCfg(flags, **kwargs)
    result = ComponentAccumulator()
    from MuonConfig.MuonCalibrationConfig import MdtCalibrationToolCfg
    kwargs.setdefault("MdtCalibrationTool",result.popToolsAndMerge(MdtCalibrationToolCfg(flags, name="MdtTrackFindingCalibTool",
                                                                                        DoPropagationCorrection=True,
                                                                                        DoPropagationTimeUncert=False )) )
    kwargs.setdefault("sTgcPrecCoordErrorScale", 1.5)
    the_tool = result.popToolsAndMerge(MuonSpacePointCalibratorCfg(flags, **kwargs))
    result.setPrivateTools(the_tool)
    return result