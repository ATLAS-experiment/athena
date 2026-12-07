#!/usr/bin/env python
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# art-description: Trigger RDO to RDOTrig test running GPU traccc G200 tracking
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

from TrigValTools.TrigValSteering import Test, CheckSteps, ExecStep
from AthenaConfiguration.TestDefaults import defaultConditionsTags

from argparse import ArgumentParser
parser = ArgumentParser()
parser.add_argument('--CI', action='store_true', help='Run the test in CI mode, restricting the number of events')
args = parser.parse_args()

preExec = ';'.join([
    'flags.Trigger.useActsTracking=True',
    'flags.Trigger.EFTrackPipeline=\'G200\'',
    'flags.Trigger.AODEDMSet=\'AODFULL\'',
    'flags.Trigger.triggerMenuSetup=\'MC_pp_run4\'',
    'flags.Trigger.selectChains=[\'EF_mu6_idperf_L1MU5VF\']',

    'flags.Tracking.doTruth=False',
    'flags.Tracking.doITkFastTracking=True',
    'flags.Tracking.ITkActsPass.doAthenaToActsCluster=False',
    'flags.Tracking.doPixelDigitalClustering=True',

    'flags.Detector.EnableHGTD=False',

    'flags.Acts.Device.doClusterization=True',
    'flags.Acts.Device.doSeeding=True',
    'flags.Acts.Device.doTrackReconstruction=True',
    'flags.Acts.TrackingGeometry.UseBlueprint=True',
    'flags.Acts.TrackingGeometry.BuildDetrayGeometry=True',
])

# Generate configuration run file
run = ExecStep.ExecStep()
run.type = 'Reco_tf'
run.input = 'ttbar_pu200_Run4'
run.max_events = 50 if args.CI else -1
run.threads = 8
run.concurrent_events = 8
run.args = '--outputRDO_TRIGFile=RDO_TRIG.pool.root'
run.args += f' --conditionsTag "default:{defaultConditionsTags.RUN4_MC}"'
run.args += ' --preInclude "ActsConfig.ActsCIFlags.actsProductionFlags"'
run.args += f' --preExec "all:{preExec:s};"'

# The full test configuration
test = Test.Test()
test.art_type = 'grid'
test.exec_steps = [run]
check_log = CheckSteps.CheckLogStep('CheckLog')
check_log.log_file = run.get_log_file_name()
test.check_steps = [check_log]

import sys
sys.exit(test.run())
