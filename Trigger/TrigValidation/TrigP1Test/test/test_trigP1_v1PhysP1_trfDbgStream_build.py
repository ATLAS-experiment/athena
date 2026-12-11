#!/usr/bin/env python
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# art-description: perform debug recovery from PU crash using PhysicsP1 menu
# art-type: build
# art-include: main/Athena/x86_64-el9-gcc15-opt
# art-include: 24.0/Athena

from TrigValTools.TrigValSteering import Test, ExecStep, CheckSteps


#====================================================================================================
# HLT BS_RDO->RAW
hlt = ExecStep.ExecStep()
hlt.type = 'Trig_reco_tf'
hlt.threads = 1
hlt.concurrent_events = 1
hlt.max_events = 50
hlt.args =  ' --preExec="Trigger.triggerMenuSetup=\'PhysicsP1_pp_run3_v1\'"'
hlt.args += ' --streamSelection=Main,BphysDelayed,VBFDelayed'
hlt.args += ' --prodSysBSRDO True'
hlt.args += ' --outputBSFile=RAW.pool.root'
hlt.args += ' --outputHIST_DEBUGSTREAMMONFile=HIST_DEBUGSTREAMMON.ntup.root' # Turn on debug recovery step
hlt.input = 'data_dbg_stream'

# FIXME: Since we do not have debug stream files from runs taken with release 25, we force
#        the current release/menu (with athenaEF) to be used for the recovery. Remove these
#        lines again once we have an updated input file.
hlt.args += ' --asetup BSRDOtoRAW:Athena,main,latest'
hlt.args += ' --preExec="BSRDOtoRAW:Trigger.doLVL1=True"'

#====================================================================================================
# The full test
test = Test.Test()
test.art_type = 'build'
test.exec_steps = [hlt]
test.check_steps = CheckSteps.default_check_steps(test)

from TrigValTools.TrigValSteering.CheckSteps import LogMergeStep

# Rename Trig_reco_tf.log to athena.log for linking in ART Monitor
logmerge = LogMergeStep()
logmerge.merged_name = 'athena.log'
logmerge.log_files = ['Trig_reco_tf.log']
test.check_steps.append(logmerge)

# Overwrite default MessageCount settings
msgcount = test.get_step("MessageCount")
msgcount.required = False

test.check_steps.remove(test.get_step("ZeroCounts"))

import sys
sys.exit(test.run())
