# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Test of the NSW bytestream decoding into xAOD RDOs: the RDOs are compared to the ones of the legacy decoding"""

if __name__ == "__main__":
    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    from AthenaConfiguration.ComponentFactory import CompFactory
    from MuonConfig.MuonBytestreamDecodeConfig import (
        MmBytestreamDecodeCfg, MmRDODDecoderCfg, sTgcBytestreamDecodeCfg, sTgcRODDecoderCfg)
    from MuonConfig.MuonConfigUtils import executeTest
    from MuonGeoModelTestR4.testGeoModel import MuonPhaseIITestDefaults, SetupArgParser, setupGeoR4TestCfg
    from MuonNSW_CnvToolsR4.NswRdoCnvConfig import (
        MmByteStreamDecoderCfg, MmByteStreamDecoderToolCfg, NswRdoCompareCfg, NswRdoSeededDecodingTestCfg,
        sTgcByteStreamDecoderCfg, sTgcByteStreamDecoderToolCfg)

    parser = SetupArgParser()
    parser.add_argument("--tech", choices=["MM", "sTGC"], required=True)
    parser.add_argument("--mode", choices=["all", "robIds", "hashIds"], default="all",
                        help="all ROBs of the event or the ROBs / modules of a list of ids")
    parser.set_defaults(inputFile=MuonPhaseIITestDefaults.DATA_BS[:1], nEvents=20)
    args = parser.parse_args()

    flags = initConfigFlags()

    flags, cfg = setupGeoR4TestCfg(args, flags)
    isMm = args.tech == "MM"
    if args.mode == "all":
        cfg.merge(MmBytestreamDecodeCfg(flags) if isMm else sTgcBytestreamDecodeCfg(flags))
        cfg.merge(MmByteStreamDecoderCfg(flags) if isMm else sTgcByteStreamDecoderCfg(flags))
    else:
        if isMm:
            legacyTool = CompFactory.Muon.MM_RawDataProviderTool(
                "MM_RawDataProviderTool", Decoder=cfg.popToolsAndMerge(MmRDODDecoderCfg(flags)))
        else:
            legacyTool = CompFactory.Muon.STGC_RawDataProviderTool(
                "sTgcRawDataProviderTool", Decoder=cfg.popToolsAndMerge(sTgcRODDecoderCfg(flags)))
        tool = MmByteStreamDecoderToolCfg(flags) if isMm else sTgcByteStreamDecoderToolCfg(flags)
        cfg.merge(NswRdoSeededDecodingTestCfg(flags, LegacyTool=legacyTool, Tool=cfg.popToolsAndMerge(tool),
                                              Technology=args.tech, UseHashIds=args.mode == "hashIds"))
    # only the RDOs of the technology under test are compared
    digitsOff = {"MmDigitContainer": "", "MmLegacyDigitContainer": "", "sTgcDigitContainer": "",
                 "sTgcLegacyDigitContainer": ""}
    otherTechOff = {"sTgcRdoContainer": ""} if isMm else {"MmRdoContainer": ""}
    cfg.merge(NswRdoCompareCfg(flags, **digitsOff, **otherTechOff))
    executeTest(cfg)
