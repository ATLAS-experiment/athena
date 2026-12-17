# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import BeamType
from RngComps.RngCompsConfig import AthRNGSvcCfg


def CTPSimulationPhase2Cfg(flags, globalCTPKey=""):
    acc = ComponentAccumulator()
    acc.merge(AthRNGSvcCfg(flags))

    acc.addEventAlgo(CompFactory.LVL1CTP.CTPSimulationPhase2("CTPSimulationPhase2",
                                                        ApplyPrescales = flags.Trigger.CTP.ApplyPrescales,
                                                        GlobalCTPInput = globalCTPKey,
                                                        ForceBunchGroupPattern = flags.Beam.Type is not BeamType.Cosmics))

    return acc


if __name__ == "__main__":
    # Self-test: run the Phase-2 CTP simulation on the test menu, with test inputs
    # from CTPTestInputProducer, e.g. python -m TrigT1CTP.CTPSimulationPhase2Config
    import sys
    from AthenaCommon.Utils.unixtools import find_datafile
    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    from AthenaConfiguration.TestDefaults import defaultTestFiles
    from AthenaConfiguration.MainServicesConfig import MainServicesCfg
    from ByteStreamCnvSvc.ByteStreamConfig import ByteStreamReadCfg

    flags = initConfigFlags()
    flags.Input.Files = defaultTestFiles.RAW_RUN3_DATA24
    flags.Exec.MaxEvents = 20
    flags.Concurrency.NumThreads = 1
    flags.Trigger.doHLT = False
    flags.Trigger.CTP.ApplyPrescales = True
    flags.fillFromArgs()
    flags.lock()

    acc = MainServicesCfg(flags)
    acc.merge(ByteStreamReadCfg(flags))
    # load the test menu
    acc.addService(CompFactory.getComp("TrigConf::LVL1ConfigSvc")("LVL1ConfigSvc",
                                                                  InputType = "FILE",
                                                                  L1JsonFileName = find_datafile("TrigT1CTP/Phase2_test_menu.json"),
                                                                  HLTJsonFileName = ""),
                                                                  create = True)
    # load the test prescales
    acc.addCondAlgo(CompFactory.getComp("TrigConf::L1PrescaleCondAlg")("L1PrescaleCondAlg",
                                                                       Source = "FILE",
                                                                       Filename = find_datafile("TrigT1CTP/Phase2_test_prescales.json")))
    # test inputs
    acc.addEventAlgo(CompFactory.LVL1CTP.CTPTestInputProducer("CTPTestInputProducer",
                                                              GlobalCTPOutput = "GlobalCTP"))
    acc.merge(CTPSimulationPhase2Cfg(flags, globalCTPKey="GlobalCTP"))

    sys.exit(acc.run().isFailure())
