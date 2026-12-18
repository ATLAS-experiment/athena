# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Unit test of the digit <-> xAOD RDO converters: hand-made digits -> RDOs -> decoded digits, for one technology"""

if __name__ == "__main__":
    from MuonConfig.MuonConfigUtils import executeTest
    from MuonGeoModelTestR4.testGeoModel import MuonPhaseIITestDefaults, SetupArgParser, setupGeoR4TestCfg
    from MuonNSW_CnvToolsR4.NswRdoCnvConfig import (
        MmDigitToRdoCfg, MmRdoToDigitCfg, NswRdoRoundTripTestCfg, NswRdoTestDigitMakerCfg,
        sTgcDigitToRdoCfg, sTgcRdoToDigitCfg)

    parser = SetupArgParser()
    parser.add_argument("--tech", choices=["MM", "sTGC"], required=True)
    parser.set_defaults(inputFile=MuonPhaseIITestDefaults.HITS_PG_R4[:1], defaultGeoFile="RUN4", nEvents=1)
    args = parser.parse_args()

    flags, cfg = setupGeoR4TestCfg(args)
    if args.tech == "MM":
        cfg.merge(NswRdoTestDigitMakerCfg(flags, sTgcDigitContainer=""))
        cfg.merge(MmDigitToRdoCfg(flags))
        cfg.merge(MmRdoToDigitCfg(flags, OutputObjectName="MM_DIGITS_roundTrip"))
        cfg.merge(NswRdoRoundTripTestCfg(flags, sTgcDigitContainer=""))
    else:
        cfg.merge(NswRdoTestDigitMakerCfg(flags, MmDigitContainer=""))
        cfg.merge(sTgcDigitToRdoCfg(flags))
        cfg.merge(sTgcRdoToDigitCfg(flags, OutputObjectName="sTGC_DIGITS_roundTrip"))
        cfg.merge(NswRdoRoundTripTestCfg(flags, MmDigitContainer=""))
    executeTest(cfg)
