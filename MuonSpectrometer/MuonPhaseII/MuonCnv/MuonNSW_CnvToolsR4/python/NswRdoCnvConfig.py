# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from MuonConfig.MuonCalibrationConfig import NSWCalibToolCfg
from MuonConfig.MuonGeometryConfig import MuonIdHelperSvcCfg


def _nswCnvAlgCfg(flags, algName, name, **kwargs):
    """Return ComponentAccumulator with an NSW digit <-> xAOD RDO conversion algorithm"""
    acc = ComponentAccumulator()
    kwargs.setdefault("MuonIdHelperSvc", acc.getPrimaryAndMerge(MuonIdHelperSvcCfg(flags)))
    kwargs.setdefault("CalibrationTool", acc.popToolsAndMerge(NSWCalibToolCfg(flags)))
    acc.addEventAlgo(getattr(CompFactory.MuonR4, algName)(name, **kwargs))
    return acc


def MmDigitToRdoCfg(flags, name="MmDigitToRdoAlg", **kwargs):
    """Return ComponentAccumulator with the MM digit -> xAOD::MmRDO algorithm"""
    return _nswCnvAlgCfg(flags, "MmDigitToRdoAlg", name, **kwargs)


def MmRdoToDigitCfg(flags, name="MmRdoToDigitAlg", **kwargs):
    """Return ComponentAccumulator with the xAOD::MmRDO -> MM digit algorithm"""
    return _nswCnvAlgCfg(flags, "MmRdoToDigitAlg", name, **kwargs)


def sTgcDigitToRdoCfg(flags, name="sTgcDigitToRdoAlg", **kwargs):
    """Return ComponentAccumulator with the sTGC digit -> xAOD::sTgcRDO algorithm"""
    return _nswCnvAlgCfg(flags, "sTgcDigitToRdoAlg", name, **kwargs)


def sTgcRdoToDigitCfg(flags, name="sTgcRdoToDigitAlg", **kwargs):
    """Return ComponentAccumulator with the xAOD::sTgcRDO -> sTGC digit algorithm"""
    return _nswCnvAlgCfg(flags, "sTgcRdoToDigitAlg", name, **kwargs)


def NswRdoCompareCfg(flags, name="NswRdoCompareAlg", **kwargs):
    """Return ComponentAccumulator with the check of the xAOD RDO conversions against the legacy chain"""
    acc = ComponentAccumulator()
    kwargs.setdefault("MuonIdHelperSvc", acc.getPrimaryAndMerge(MuonIdHelperSvcCfg(flags)))
    acc.addEventAlgo(CompFactory.MuonR4.NswRdoCompareAlg(name, **kwargs))
    return acc


def NswRdoTestDigitMakerCfg(flags, name="NswRdoTestDigitMakerAlg", **kwargs):
    """Return ComponentAccumulator with the algorithm writing the hand-made digits of the unit tests"""
    acc = ComponentAccumulator()
    kwargs.setdefault("MuonIdHelperSvc", acc.getPrimaryAndMerge(MuonIdHelperSvcCfg(flags)))
    acc.addEventAlgo(CompFactory.MuonR4.NswRdoTestDigitMakerAlg(name, **kwargs))
    return acc


def NswRdoRoundTripTestCfg(flags, name="NswRdoRoundTripTestAlg", **kwargs):
    """Return ComponentAccumulator with the algorithm checking the RDOs and decoded digits of the unit tests"""
    acc = ComponentAccumulator()
    kwargs.setdefault("MuonIdHelperSvc", acc.getPrimaryAndMerge(MuonIdHelperSvcCfg(flags)))
    acc.addEventAlgo(CompFactory.MuonR4.NswRdoRoundTripTestAlg(name, **kwargs))
    return acc
