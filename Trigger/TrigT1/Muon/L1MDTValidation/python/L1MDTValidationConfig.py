# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator

def L1MDTValCfg(flags, name="L1MDTTester", outFile="L1MdtSimTest.root", **kwargs):
    """
    Configure the L1 MDT validation algorithm and its output.
    """
    acc = ComponentAccumulator()
    kwargs.setdefault("RPCCandKey", "L1RPCCandData")
    kwargs.setdefault("MDTCandKey", "L1MDTCandData")
    kwargs.setdefault("CandidateInfoKey", "L1MDTCandidateInfo")

    from MuonConfig.MuonConfigUtils import setupHistSvcCfg
    acc.merge(setupHistSvcCfg(flags,outFile=outFile, outStream="MUONL1VALIDSTREAM"))
    from ActsAlignmentAlgs.AlignmentAlgsConfig import ActsGeometryContextAlgCfg
    acc.merge(ActsGeometryContextAlgCfg(flags))
    alg = CompFactory.L1Muon.L1MDTValidation(name=name, **kwargs)
    acc.addEventAlgo(alg)
    return acc
