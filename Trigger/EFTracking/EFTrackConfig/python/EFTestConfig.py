#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from TrigValTools.TrigValSteering import ExecStep
from AthenaConfiguration.TestDefaults import defaultConditionsTags
from itertools import chain
from enum import Enum


# GPU offloading configurations supported in these tests
class GPUOffloading(Enum):
    GPUTracking = 1 # returning tracks, seeding with GBTS (G230)
    GPUSeeding = 2 # returning seeds, seeding with GBTS (G130)

# Toggle between test outputs
class TestOutput(Enum):
    RDOTrig = 1 # Running RDOtoRDOTrig
    AOD = 2 # Running RDOtoRDOTrig then RAWtoALL

def getChainsForSignatures(signatureList):
    signatureChainDict = {
        # The standard testing chain
        "Test" : ['EF_mu6_idperf_L1MU5VF'],
        "Jet" : [
            ## Single small-R jet
            'EF_j20_roiftf_preselj20_L1RD0_FILLED',
            'EF_j45_pf_ftf_preselj20_L1jJ40',
            'EF_j360_pf_ftf_preselj225_L1jJ160',
            ## Single large-R jet
            'EF_j100_a10sd_cssk_pf_jes_ftf_L1jJ40',
            'EF_j460_a10sd_cssk_pf_jes_ftf_preselj225_L1jJ160',
            ## HT triggers
            'EF_j0_HT940_pf_ftf_preselj180_L1HT190-jJ40s5pETA21',
            'EF_j0_HT1000XX0eta240XX020jvt_pf_ftf_presel4c40_L1HT190-jJ40s5pETA21',
            ## multijet trigger
            'EF_6j65_pf_ftf_presel6j40_L14jJ40',
            ## VBF trigger
            'EF_j70_j50a_j0_DJMASS1000j50dphi200x400deta_L1jMJJ-500-NFF',
        ],
        "Bjet" : [
            'EF_j45_0eta290_020jvt_boffperf_pf_ftf_L1jJ50',
            'EF_j80_0eta290_020jvt_boffperf_pf_ftf_L1jJ70',
        ],
        "Tau" : [
            'EF_tau20_idperf_L1eTAU12',
            'EF_tau25_idperf_L1cTAU20M',
            'EF_tau35_mediumGNTau_tau25_mediumGNTau_03dRAB28_L1cTAU30M_2cTAU20M_DR-eTAU30eTAU20-jJ55',
        ],
        "MET" : [
            'EF_xe65_cell_xe90_pfopufit_L1jXE100',
            'EF_xe90_pfopufit_L1jXE100',
        ],
        "Egamma" : [
            'EF_e26_idperf_loose_L1eEM26M',
            'EF_e26_idperf_tight_L1eEM26M',
            'EF_e28_idperf_loose_L1eEM28M',
            'EF_e5_idperf_tight_L1eEM5',
            'EF_e5_idperf_tight_nogsf_L1eEM5',
            ## Electron TnP
            'EF_e26_lhtight_e14_idperf_tight_nogsf_probe_50invmAB130_L1eEM26M',
            'EF_e26_lhtight_e14_idperf_tight_probe_50invmAB130_L1eEM26M',
            ## Electron LRT
            'EF_e20_idperf_loose_lrtloose_L1eEM18L',
            'EF_e26_lhtight_ivarloose_e30_lhloose_nopix_lrtmedium_probe_L1eEM26M',
            'EF_e26_lhtight_ivarloose_e5_idperf_loose_lrtloose_probe_L1eEM26M',
            'EF_e30_idperf_loose_lrtloose_L1eEM26M',
            'EF_e30_lhloose_nopix_lrtmedium_probe_g25_medium_L1eEM24L',
            'EF_e5_idperf_loose_lrtloose_probe_g25_medium_L1eEM24L',
        ],
        "Muon" : [
            'EF_mu24_idperf_L1MU14FCH',
            'EF_mu26_ivarperf_L1MU14FCH',
            'EF_mu4_mu4_idperf_1invmAB5_L12MU3VF',
            'EF_mu6_idperf_L1MU5VF',
            ## Muon TnP
            'EF_mu14_mu14_idtp_idZmumu_L12MU8F',
            ## Muon LRT
            'EF_mu20_LRT_idperf_L1MU14FCH',
        ]
    }

    missing = [k for k in signatureList if k not in signatureChainDict]
    if missing:
        raise KeyError(f"Keys not found in dictionary: {missing}")

    return list(chain.from_iterable(signatureChainDict[k] for k in signatureList))


def getRDOtoRDOTrigStep(maxEvents = -1, gpuConfig=GPUOffloading.GPUTracking, testOutput=TestOutput.RDOTrig):

    # GPUTracking settings - default
    doTrackReconstruction = True
    chains = getChainsForSignatures(["Muon"])

    if gpuConfig == GPUOffloading.GPUSeeding:
        doTrackReconstruction = False
        chains = getChainsForSignatures(["Jet", "Tau", "MET", "Egamma", "Muon"])


    allFlags = ';'.join([
        'flags.Trigger.useActsTracking=True',
        'flags.Trigger.EFTrackPipeline=\'G200\'',
        'flags.Trigger.AODEDMSet=\'AODFULL\'',
    ])

    rdoToRdoTrigFlags = ';'.join([
        'flags.Trigger.triggerMenuSetup=\'MC_pp_run4\'',
        f'flags.Trigger.selectChains={chains}',

        'flags.Tracking.doTruth=False',
        'flags.Tracking.ITkActsPass.doAthenaToActsCluster=False',
        'flags.Tracking.doPixelDigitalClustering=True',

        'flags.Detector.EnableHGTD=False',

        'flags.Acts.Device.doClusterization=True',
        'flags.Acts.Device.doSeeding=True',
        f'flags.Acts.Device.doTrackReconstruction={doTrackReconstruction}',
        'from ActsConfig.ActsConfigFlags import SeedingStrategy',
        'flags.Acts.Device.seedingStrategy=SeedingStrategy.Gbts',
        'flags.Acts.TrackingGeometry.BuildDetrayGeometry=True'
    ])

    # default - RDOTrig
    testOutputArgs = '--outputRDO_TRIGFile=RDO_TRIG.pool.root'
    if testOutput == TestOutput.AOD:
        testOutputArgs += ' --outputAODFile=AOD.pool.root --steering "doRDO_TRIG"'

    run = ExecStep.ExecStep()
    run.type = 'Reco_tf'
    run.input = 'ttbar_pu200_Run4'
    run.max_events = maxEvents
    run.threads = 8
    run.args = testOutputArgs
    run.args += f' --conditionsTag "default:{defaultConditionsTags.RUN4_MC}"'
    run.args += ' --preInclude "ActsConfig.ActsCIFlags.actsProductionFlags"'
    run.args += f' --preExec "all:{allFlags:s};" "RDOtoRDOTrigger:{rdoToRdoTrigFlags:s};"'


    return run