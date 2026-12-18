# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from TrigValTools.TrigValSteering import ExecStep
from AthenaConfiguration.TestDefaults import defaultConditionsTags

def prepare_acts_rdo2aod(pipeline : str):
    _args = [
        'flags.Trigger.triggerMenuSetup=\'MC_pp_run4\'',
        'flags.Trigger.AODEDMSet=\'AODFULL\'',
        'flags.Tracking.doPixelDigitalClustering=True',
        'from TrkConfig.TrkConfigFlags import TrackingComponent',
        'flags.Tracking.recoChain = [TrackingComponent.ActsChain]',
        'from ActsConfig.ActsConfigFlags import PixelCalibrationStrategy',
        'flags.Acts.PixelPostSelectionCalibration = PixelCalibrationStrategy.Uncalibrated'
    ]

    if pipeline == "C230":
        _args.append('from ActsConfig.ActsConfigFlags import SeedingStrategy')
        _args.append('flags.Tracking.ITkActsPass.PixelSeedingStrategy=SeedingStrategy.Gbts')

    preExec = ';'.join(_args)

    rdo2aod = ExecStep.ExecStep()
    rdo2aod.type = 'Reco_tf'
    rdo2aod.input = 'ttbar_pu200_Run4'
    rdo2aod.threads = 8
    rdo2aod.max_events = 200
    rdo2aod.args = '--outputAODFile=AOD.pool.root --steering "doRDO_TRIG"'
    rdo2aod.args += ' --perfmon fullmonmt'
    rdo2aod.args += f' --preExec "all:{preExec};"'
    rdo2aod.args += ' --preInclude "all:Campaigns.MC23PhaseIIPileUp200"'
    rdo2aod.args += ' --conditionsTag f"default:{defaultConditionsTags.RUN4_MC}"'
    rdo2aod.args += ' --ignorePatterns ""'
    rdo2aod.timeout = 5400 # default = 3600 s
    rdo2aod.flags = ['Trigger.useActsTracking=True',
                     'Acts.useCache=True',
                     'Trigger.doRuntimeNaviVal=True',
                     'Scheduler.ShowDataDeps = True',
                     'Scheduler.ShowDataFlow = True',
                     f'IOVDb.GlobalTag=\'{defaultConditionsTags.RUN4_MC}\'',
                     ]

    return rdo2aod

def run_idtpm():

    ana = ExecStep.ExecStep('runIDTPM')
    ana.type = 'other'
    ana.input= ''
    ana.executable = 'runIDTPM.py'
    #ana.input = ''
    ana.args = '--inputFileNames AOD.pool.root --trkAnaCfgFile InDetTrackPerfMon/TrigRun4MenuSubset_vs_offl.json'

    return ana



