# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory


def L1MuonBarrelAlgCfg(flags, name="L1MuonBarrelAlg", **kwargs):
    """Configure the second stage of the Run-4+ Barrel Sector Logic."""
    result = ComponentAccumulator()
    result.addEventAlgo(CompFactory.L1Muon.L1MuonBarrelAlg(name, **kwargs))
    return result


def L1MuonRPCChainCfg(flags, **kwargs):
    """Configure the minimal S1RPC-to-Barrel data-flow chain."""
    result = ComponentAccumulator()

    from L1MuonS1RPC.RPCPatternMatchingConfig import RPCPatternMatchingCfg

    result.merge(RPCPatternMatchingCfg(flags, **kwargs.pop("S1RPC", {})))
    result.merge(L1MuonBarrelAlgCfg(flags, **kwargs.pop("Barrel", {})))
    if kwargs:
        raise TypeError(f"Unexpected configuration groups: {sorted(kwargs)}")
    return result


if __name__ == "__main__":

    from MuonGeoModelTestR4.testGeoModel import (
        setupGeoR4TestCfg,
        SetupArgParser,
        MuonPhaseIITestDefaults,
    )
    from MuonConfig.MuonConfigUtils import executeTest

    parser = SetupArgParser()
    parser.set_defaults(inputFile=MuonPhaseIITestDefaults.RDO_R3)
    parser.set_defaults(nEvents=20)

    args = parser.parse_args()

    from AthenaConfiguration.AllConfigFlags import initConfigFlags

    flags = initConfigFlags()
    flags.Common.MsgSuppression = False
    flags.Output.RDOFileName = "L1MuonBarrel.RDO.pool.root"

    flags, acc = setupGeoR4TestCfg(args, flags)

    # Same input preparation as the L1MuonS1RPC standalone test.
    from MuonConfig.MuonByteStreamCnvTestConfig import RpcRdoToRpcDigitCfg

    acc.merge(RpcRdoToRpcDigitCfg(flags))
    from DerivationFrameworkMCTruth.MCTruthCommonConfig import HepMCtoXAODTruthCfg

    acc.merge(HepMCtoXAODTruthCfg(flags))

    from AthenaCommon.Constants import DEBUG
    acc.merge(
        L1MuonRPCChainCfg(
            flags,
            S1RPC={"OutputLevel": DEBUG},
            Barrel={"OutputLevel": DEBUG},
        )
    )

    from OutputStreamAthenaPool.OutputStreamConfig import OutputStreamCfg

    acc.merge(
        OutputStreamCfg(
            flags,
            "RDO",
            ItemList=[
                "xAOD::L1RPCCandDataContainer#L1RPCCandData",
                "xAOD::AuxContainerBase#L1RPCCandDataAux.",
                "xAOD::SectorLogicCandDataContainer#L1BarrelCandData",
                "xAOD::SectorLogicCandDataAuxContainer#L1BarrelCandDataAux.",
            ],
            takeItemsFromInput=False,
        )
    )

    executeTest(acc)
