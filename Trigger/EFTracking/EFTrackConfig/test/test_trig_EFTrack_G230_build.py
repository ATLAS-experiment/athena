#!/usr/bin/env python
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from TrigValTools.TrigValSteering import Test, CheckSteps
from EFTrackConfig.EFTestConfig import getRDOtoRDOTrigStep, GPUOffloading, TestOutput

run = getRDOtoRDOTrigStep(maxEvents = 50, gpuConfig=GPUOffloading.GPUTracking, testOutput=TestOutput.RDOTrig)

# The full test configuration
test = Test.Test()
test.art_type = 'build'
test.exec_steps = [run]
check_log = CheckSteps.CheckLogStep('CheckLog')
check_log.log_file = run.get_log_file_name()
test.check_steps = [check_log]
import sys
sys.exit(test.run())
