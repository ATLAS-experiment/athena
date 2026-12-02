#!/usr/bin/env python
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from MuonGeoModelTestR4.testGeoModel import SetupArgParser, setupGeoR4TestCfg

parser = SetupArgParser()
parser.add_argument("--outputFile", help='Name of output file', default="M_output.root")
args = parser.parse_args()

from AthenaConfiguration.AllConfigFlags import initConfigFlags
flags = initConfigFlags()
flags.PhysVal.OutputFileName = args.outputFile
flags.PhysVal.doMuon = True
flags.Muon.scheduleActsReco = True

# Locks the flags
flags, acc = setupGeoR4TestCfg(args, flags)

from PhysValMonitoring.PhysValMonitoringConfig import PhysValMonitoringCfg
acc.merge(PhysValMonitoringCfg(flags))

from MuonConfig.MuonConfigUtils import executeTest
executeTest(acc)
