#Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaCommon.Logging import logging
_log = logging.getLogger(__name__)


if __name__ == "__main__":
    from MuonGeoModelTestR4.testGeoModel import setupGeoR4TestCfg, SetupArgParser, MuonPhaseIITestDefaults
    from MuonConfig.MuonConfigUtils import executeTest, setupHistSvcCfg
    parser = SetupArgParser()
    parser.set_defaults(inputFile= MuonPhaseIITestDefaults.RDO_R3)
    parser.set_defaults(nEvents = 20)
    parser.add_argument("--run-mdt-validation", action="store_true", help="Run the L1 MDT validation algorithm")
    args = parser.parse_args()
    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    flags = initConfigFlags()
    flags.Detector.GeometryRPC = True  
    flags.Detector.GeometryTGC = True
    flags.Detector.GeometryMM = True
    flags.Detector.GeometrysTGC = True
    flags.Detector.GeometryMDT = True
    flags.Common.MsgSuppression = False
    flags.Output.RDOFileName = "test.RDO.pool.root"
    flags, acc = setupGeoR4TestCfg(args, flags)
    from AthenaCommon.Constants import DEBUG

    run_rpc_chain = flags.Detector.GeometryRPC
    run_mdt_chain = run_rpc_chain and flags.Detector.GeometryMDT
    run_mdt_validation = args.run_mdt_validation and run_mdt_chain
    if args.run_mdt_validation and not run_mdt_chain:
        raise RuntimeError(
            "Cannot run the L1 MDT validation algorithm because the MDT chain is disabled. "
            "Enable RPC and MDT geometry to run L1 MDT validation."
        )
    if not run_rpc_chain:
        _log.warning(
            "Skipping the truth-based RPC and dependent MDT chains")
    elif not run_mdt_chain:
        _log.warning("Skipping the MDT chain because MDT geometry is disabled")

    acc.merge(setupHistSvcCfg(flags,outFile = "L1MuonFullChain.root",
                                    outStream = "EXPERT"))

    if run_rpc_chain:
        from DerivationFrameworkMCTruth.MCTruthCommonConfig import HepMCtoXAODTruthCfg
        acc.merge(HepMCtoXAODTruthCfg(flags))
        from MuonConfig.MuonByteStreamCnvTestConfig import RpcRdoToRpcDigitCfg
        acc.merge(RpcRdoToRpcDigitCfg(flags))
        ## Create the xAOD::TruthParticles for RPC simulation

        from L1MuonS1RPC.S1RPCConfig import RPCSimCfg
        acc.merge(RPCSimCfg(flags,
            OutputLevel=DEBUG))

    from L1MuonS1TGC.L1MuonS1TGCConfig import L1MuonTGCSimCfg
    acc.merge(L1MuonTGCSimCfg(flags,
        configureHistSvc=False,
        OutputLevel=DEBUG))

    from L1MuonEndcap.L1MuonEndcapConfig import L1MuonEndcapAlgCfg
    acc.merge(L1MuonEndcapAlgCfg(flags))

    if run_mdt_chain:
        from MuonConfig.MuonRdoDecodeConfig import MdtRDODecodeCfg
        acc.merge(MdtRDODecodeCfg(flags, name = "MdtRdoToMdtPrepData",
                                         RDOContainer = "MDTCSM" ))

        from RegionSelector.RegSelToolConfig import regSelTool_MDT_Cfg
        from L1MuonMDT.L1MuonMDTConfig import L1MuonMDTSimCfg
        acc.merge(L1MuonMDTSimCfg(flags,
                                 name = "L1MuonMDTSim",
                                 OutputLevel = DEBUG,
                                 RegSel_MDT = acc.popToolsAndMerge(regSelTool_MDT_Cfg(flags))
                                ))

    from MuonConfig.MuonByteStreamCnvTestConfig import STGC_RdoToDigitCfg, MM_RdoToDigitCfg
    
    if flags.Detector.GeometrysTGC:
        acc.merge(STGC_RdoToDigitCfg(flags, sTgcRdoContainer="sTGCRDO", sTgcDigitContainer="sTGC_DIGITS"))

    if flags.Detector.GeometryMM:
        acc.merge(MM_RdoToDigitCfg(flags, MmRdoContainer="MMRDO", MmDigitContainer="MM_DIGITS"))

    from L1MuonNSW.L1MuonNSWConfig import L1MuonNSWSimCfg
    acc.merge(L1MuonNSWSimCfg(flags, name="L1MuonNSWSim", OutputLevel=DEBUG))

    print("=== Registered services ===")
    for svc in acc.getServices():
        print(svc.name)

    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg
    itemList = []
    if run_rpc_chain:
        itemList += [
            "xAOD::L1RPCCandDataContainer#L1RPCCandData",
            "xAOD::L1RPCCandDataAuxContainer#L1RPCCandDataAux.",
        ]
    if run_mdt_chain:
        itemList += [
            "xAOD::L1MDTCandDataContainer#L1MDTCandData",
            "xAOD::L1MDTCandDataAuxContainer#L1MDTCandDataAux."
        ]
    itemList += [
        "xAOD::L1TGCCandDataContainer#L1TGCCandData",
        "xAOD::L1TGCCandDataAuxContainer#L1TGCCandDataAux.",
        "xAOD::SectorLogicCandDataContainer#L1EndcapCandData",
        "xAOD::SectorLogicCandDataAuxContainer#L1EndcapCandDataAux.",
        "xAOD::L1NSWCandDataContainer#L1NSWCandidates",
        "xAOD::L1NSWCandDataAuxContainer#L1NSWCandidatesAux."
    ]

    if run_mdt_validation:
        from L1MDTValidation.L1MDTValidationConfig import L1MDTValCfg
        acc.merge(L1MDTValCfg(flags, name="L1MDTValAlg", outFile="L1MDTValidation.root"))

    acc.merge(OutputStreamCfg(flags,
                              "RDO",
                              ItemList=itemList,
                              takeItemsFromInput=False))



    executeTest(acc)
