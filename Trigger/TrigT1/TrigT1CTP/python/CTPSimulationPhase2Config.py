# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.Enums import BeamType
from RngComps.RngCompsConfig import AthRNGSvcCfg


def CTPSimulationPhase2Cfg(flags, globalCTPKey="", l1menu=None):
    acc = ComponentAccumulator()
    acc.merge(AthRNGSvcCfg(flags))

    alg = CompFactory.LVL1CTP.CTPSimulationPhase2("CTPSimulationPhase2",
                                                 ApplyPrescales = flags.Trigger.CTP.ApplyPrescales,
                                                 GlobalCTPInput = globalCTPKey,
                                                 ForceBunchGroupPattern = flags.Beam.Type is not BeamType.Cosmics)

    if flags.Trigger.doValidationMonitoring:
        from TrigT1CTP.CTPSimulationPhase2MonConfig import CTPSimulationPhase2MonTool
        alg.MonTool = CTPSimulationPhase2MonTool(flags, l1menu=l1menu)

    acc.addEventAlgo(alg)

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
    from TriggerJobOpts.TriggerHistSvcConfig import TriggerHistSvcConfig
    from TrigConfIO.L1TriggerConfigAccess import L1MenuAccess

    flags = initConfigFlags()
    flags.Input.Files = defaultTestFiles.RAW_RUN3_DATA24
    flags.Exec.MaxEvents = 20
    flags.Concurrency.NumThreads = 1
    flags.Trigger.doHLT = False
    flags.Trigger.CTP.ApplyPrescales = True
    flags.Trigger.doValidationMonitoring = True
    flags.fillFromArgs()
    flags.lock()

    menuFile = find_datafile("TrigT1CTP/Phase2_test_menu.json")
    prescalesFile = find_datafile("TrigT1CTP/Phase2_test_prescales.json")

    acc = MainServicesCfg(flags)
    acc.merge(TriggerHistSvcConfig(flags))
    acc.merge(ByteStreamReadCfg(flags))
    # load the test menu
    acc.addService(CompFactory.getComp("TrigConf::LVL1ConfigSvc")("LVL1ConfigSvc",
                                                                  InputType = "FILE",
                                                                  L1JsonFileName = menuFile,
                                                                  HLTJsonFileName = ""),
                                                                  create = True)
    # load the test prescales
    acc.addCondAlgo(CompFactory.getComp("TrigConf::L1PrescaleCondAlg")("L1PrescaleCondAlg",
                                                                       Source = "FILE",
                                                                       Filename = prescalesFile))
    # test inputs
    acc.addEventAlgo(CompFactory.LVL1CTP.CTPTestInputProducer("CTPTestInputProducer",
                                                              GlobalCTPOutput = "GlobalCTP"))
    # labels from test menu (menuFile) for monitoring histograms
    acc.merge(CTPSimulationPhase2Cfg(flags, globalCTPKey="GlobalCTP",
                                     l1menu=L1MenuAccess(filename=menuFile)))

    sys.exit(acc.run().isFailure())
