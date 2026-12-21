#!/usr/bin/env python
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# art-description: Trigger RDO to RDOTrig to AOD test running GPU clustering, GBTS seeding and tracking with Traccc (G230 pipeline)
# art-type: grid
# art-include: main/Athena
# art-input: group.trig-hlt.mc23_valid.601229.PhPy8EG_A14_ttbar_hdamp258p75_SingleLep.recon.RDO.e8514_e8586_s4680_r17821
# art-input-nfiles: 1
# art-athena-mt: 8
# art-architecture: {"gpu_spec": {"vendor": "nvidia", "version": ">=13.3", "model": {"pattern": ".*(P100|V100).*", "excl": true}}}
# art-output: *.txt
# art-output: *.log
# art-output: log.*
# art-output: *.out
# art-output: *.err
# art-output: *.log.tar.gz
# art-output: *.new
# art-output: *.json
# art-output: expert-monitoring.root
# art-output: rootcomp.root
# art-output: *.pmon.gz
# art-output: *perfmon*
# art-output: prmon*
# art-output: *.check*

from TrigValTools.TrigValSteering import Test, CheckSteps
from EFTrackConfig.EFTestConfig import getRDOtoRDOTrigStep, GPUOffloading, TestOutput

run = getRDOtoRDOTrigStep(maxEvents=-1, gpuConfig=GPUOffloading.GPUTracking, testOutput=TestOutput.AOD)

# The full test configuration
test = Test.Test()
test.art_type = 'grid'
test.exec_steps = [run]
check_log = CheckSteps.CheckLogStep('CheckLog')
check_log.log_file = run.get_log_file_name()
test.check_steps = [check_log]

import sys
sys.exit(test.run())
