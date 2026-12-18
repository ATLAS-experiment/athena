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


def MmByteStreamDecoderToolCfg(flags, name="MmByteStreamDecoderTool", **kwargs):
    """Return ComponentAccumulator with the tool decoding the MM bytestream into xAOD::MmRDO"""
    acc = ComponentAccumulator()
    kwargs.setdefault("MuonIdHelperSvc", acc.getPrimaryAndMerge(MuonIdHelperSvcCfg(flags)))
    # The cabling correction is only applied on data, the DCS data are not used (as in MmRDODDecoderCfg)
    if not flags.Muon.MuonTrigger and not flags.Input.isMC:
        from MuonConfig.MuonCablingConfig import MmCablingCfg
        acc.merge(MmCablingCfg(flags))
    else:
        kwargs.setdefault("CablingMap", "")
    kwargs.setdefault("DcsKey", "")
    kwargs.setdefault("SkipDecoding", flags.Muon.MuonTrigger)
    acc.setPrivateTools(CompFactory.MuonR4.MmByteStreamDecoderTool(name, **kwargs))
    return acc


def MmByteStreamDecoderCfg(flags, name="MuonMmRdoProviderR4", **kwargs):
    """Return ComponentAccumulator with the algorithm running the tool decoding the MM bytestream into xAOD::MmRDO"""
    acc = ComponentAccumulator()
    kwargs.setdefault("ProviderTool", acc.popToolsAndMerge(MmByteStreamDecoderToolCfg(flags)))
    if flags.Muon.MuonTrigger:
        from RegionSelector.RegSelToolConfig import regSelTool_MM_Cfg
        kwargs.setdefault("RegionSelectionTool", acc.popToolsAndMerge(regSelTool_MM_Cfg(flags)))
    acc.addEventAlgo(CompFactory.Muon.MuonRawDataProvider(name, **kwargs), primary=True)
    return acc


def NswRdoSeededDecodingTestCfg(flags, name="NswRdoSeededDecodingTestAlg", **kwargs):
    """Return ComponentAccumulator with the test calling the legacy and the xAOD decoding tools with id lists"""
    acc = ComponentAccumulator()
    kwargs.setdefault("MuonIdHelperSvc", acc.getPrimaryAndMerge(MuonIdHelperSvcCfg(flags)))
    acc.addEventAlgo(CompFactory.MuonR4.NswRdoSeededDecodingTestAlg(name, **kwargs))
    return acc


def sTgcByteStreamDecoderToolCfg(flags, name="sTgcByteStreamDecoderTool", **kwargs):
    """Return ComponentAccumulator with the tool decoding the sTGC bytestream into xAOD::sTgcRDO"""
    acc = ComponentAccumulator()
    kwargs.setdefault("MuonIdHelperSvc", acc.getPrimaryAndMerge(MuonIdHelperSvcCfg(flags)))
    # The cabling correction is only applied on data, the DCS data are not used (as in sTgcRODDecoderCfg)
    if flags.Input.isMC:
        kwargs.setdefault("CablingMap", "")
    else:
        from MuonConfig.MuonCablingConfig import sTgcCablingCfg
        acc.merge(sTgcCablingCfg(flags))
    kwargs.setdefault("DcsKey", "")
    if kwargs["DcsKey"]:
        # the R4 geometry is only needed to find the HV section of the channels for the DCS data
        from MuonConfig.MuonGeometryConfig import MuonGeoModelCfg
        acc.merge(MuonGeoModelCfg(flags))
    kwargs.setdefault("SkipDecoding", flags.Muon.MuonTrigger)
    acc.setPrivateTools(CompFactory.MuonR4.sTgcByteStreamDecoderTool(name, **kwargs))
    return acc


def sTgcByteStreamDecoderCfg(flags, name="MuonStgcRdoProviderR4", **kwargs):
    """Return ComponentAccumulator with the algorithm running the tool decoding the sTGC bytestream into
    xAOD::sTgcRDO"""
    acc = ComponentAccumulator()
    kwargs.setdefault("ProviderTool", acc.popToolsAndMerge(sTgcByteStreamDecoderToolCfg(flags)))
    if flags.Muon.MuonTrigger:
        from RegionSelector.RegSelToolConfig import regSelTool_STGC_Cfg
        kwargs.setdefault("RegionSelectionTool", acc.popToolsAndMerge(regSelTool_STGC_Cfg(flags)))
    acc.addEventAlgo(CompFactory.Muon.MuonRawDataProvider(name, **kwargs), primary=True)
    return acc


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
