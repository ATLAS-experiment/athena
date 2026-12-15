#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from TrigValTools.TrigValSteering import ExecStep
from AthenaConfiguration.TestDefaults import defaultConditionsTags


def getRDOtoRDOTrigStep(maxEvents = -1):
    preExec = ';'.join([
        'flags.Trigger.useActsTracking=True',
        'flags.Trigger.EFTrackPipeline=\'G200\'',
        'flags.Trigger.AODEDMSet=\'AODFULL\'',
        'flags.Trigger.triggerMenuSetup=\'MC_pp_run4\'',
        'flags.Trigger.selectChains=[\'EF_mu6_idperf_L1MU5VF\']',

        'flags.Tracking.doTruth=False',
        'flags.Tracking.ITkActsPass.doAthenaToActsCluster=False',
        'flags.Tracking.doPixelDigitalClustering=True',

        'flags.Detector.EnableHGTD=False',

        'flags.Acts.Device.doClusterization=True',
        'flags.Acts.Device.doSeeding=True',
        'flags.Acts.Device.doTrackReconstruction=True',
        'from ActsConfig.ActsConfigFlags import SeedingStrategy',
        'flags.Acts.Device.seedingStrategy=SeedingStrategy.Gbts',
        'flags.Acts.TrackingGeometry.BuildDetrayGeometry=True'
    ])


    run = ExecStep.ExecStep()
    run.type = 'Reco_tf'
    run.input = 'ttbar_pu200_Run4'
    run.max_events = maxEvents
    run.threads = 8
    run.concurrent_events = 8
    run.args = '--outputRDO_TRIGFile=RDO_TRIG.pool.root'
    run.args += f' --conditionsTag "default:{defaultConditionsTags.RUN4_MC}"'
    run.args += ' --preInclude "ActsConfig.ActsCIFlags.actsProductionFlags"'
    run.args += f' --preExec "all:{preExec:s};"'

    return run