# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#------------------------------------------------------------------------#
# Dev_pp_run4.py menu for Phase-II developments 
#------------------------------------------------------------------------#

# This defines the input format of the chain and its properties with the defaults set
# always required are: name, stream and groups
# ['name', 'L1chainParts'=[], 'stream', 'groups', 'merging'=[], 'topoStartFrom'=False],

# All chains are represented as ChainProp objects in a ChainStore
from TriggerMenuMT.HLT.Config.Utility.ChainDefInMenu import ChainProp
from .SignatureDicts import ChainStore

import TriggerMenuMT.HLT.Menu.MC_pp_run4 as mc_menu

from .Physics_pp_run4 import ( SingleTauGroup,
                                  SupportPhIGroup,
                                  MultiJetGroup,
                                  MultiBjetGroup,
                                  SingleJetGroup,
                                )

DevGroup = ['Development']

def getDevSignatures():
    chains = ChainStore()

    chains['Muon'] = []
    
    chains['Egamma'] = []

    chains['Tau'] = [
        # Chains with EMTopo seed
        ChainProp(name='EF_tau0_ptonly_em_L1eTAU12', groups=SupportPhIGroup+SingleTauGroup+DevGroup, monGroups=['tauMon:online', 'tauMon:shifter']),
        ChainProp(name='EF_tau20_idperf_em_L1eTAU12', groups=SupportPhIGroup+SingleTauGroup+DevGroup, monGroups=['tauMon:online', 'tauMon:shifter']),
        ChainProp(name='EF_tau20_perf_em_L1eTAU12', groups=SupportPhIGroup+SingleTauGroup+DevGroup, monGroups=['tauMon:online', 'tauMon:shifter']),
        ChainProp(name='EF_tau20_mediumGNTau_em_L1eTAU12', groups=SupportPhIGroup+SingleTauGroup+DevGroup, monGroups=['tauMon:online', 'tauMon:shifter']), 
    ]
    
    # Hit-based per-jet z regression (HitZ) as a standalone selection on EMTopo
    # jets, nothing downstream: the calo preselection seeds the HitZ super-RoI
    # and the HZ hypo is the final one, so each chain's rate and cost are those
    # of the HitZ step alone. Working points from a likelihood scan on the
    # HitZV01 outputs, scored as the hypo does (best n-subset of the passing
    # jets); larger number = looser cut. MAXMULT keeps only the leading 30 (20
    # for six jets) jets so the hypo's combinations stay bounded at mu=200.
    # The eta range is written out (0eta400 = ITk acceptance the regression was
    # trained and scanned in, 0eta360 to study) until the Run-4 menu settles
    # its eta abbreviations.
    chains['Jet'] = [
        # |eta| < 4.0
        ChainProp(name='EF_j0_HZ87XX4j20XX0eta400_MAXMULT30XX0eta400_presel4j20XX0eta400_L13jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        ChainProp(name='EF_j0_HZ99XX4j20XX0eta400_MAXMULT30XX0eta400_presel4j20XX0eta400_L13jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        ChainProp(name='EF_j0_HZ118XX4j20XX0eta400_MAXMULT30XX0eta400_presel4j20XX0eta400_L13jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        # the likelihood discriminates much better at high jet multiplicity
        ChainProp(name='EF_j0_HZ145XX6j20XX0eta400_MAXMULT20XX0eta400_presel6j20XX0eta400_L14jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        ChainProp(name='EF_j0_HZ167XX6j20XX0eta400_MAXMULT20XX0eta400_presel6j20XX0eta400_L14jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        ChainProp(name='EF_j0_HZ196XX6j20XX0eta400_MAXMULT20XX0eta400_presel6j20XX0eta400_L14jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        # |eta| < 3.6
        ChainProp(name='EF_j0_HZ87XX4j20XX0eta360_MAXMULT30XX0eta360_presel4j20XX0eta360_L13jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        ChainProp(name='EF_j0_HZ99XX4j20XX0eta360_MAXMULT30XX0eta360_presel4j20XX0eta360_L13jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        ChainProp(name='EF_j0_HZ118XX4j20XX0eta360_MAXMULT30XX0eta360_presel4j20XX0eta360_L13jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        # the likelihood discriminates much better at high jet multiplicity
        ChainProp(name='EF_j0_HZ145XX6j20XX0eta360_MAXMULT20XX0eta360_presel6j20XX0eta360_L14jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        ChainProp(name='EF_j0_HZ167XX6j20XX0eta360_MAXMULT20XX0eta360_presel6j20XX0eta360_L14jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        ChainProp(name='EF_j0_HZ196XX6j20XX0eta360_MAXMULT20XX0eta360_presel6j20XX0eta360_L14jJ40', l1SeedThresholds=['FSNOSEED'], groups=MultiJetGroup+DevGroup),
        # Large-R UFO jets
        ChainProp(name='EF_j460C_a10sd_cssk_ufo_nojcalib_ftf_preselj225_L1jJ160', l1SeedThresholds=['FSNOSEED'], groups=SingleJetGroup+DevGroup)
    ]
    
    chains['Bjet'] = [
        # HitZ replacing the calorimeter preselection of an existing multi-b chain;
        # the legs taken from that chain keep their own eta
        ChainProp(name='EF_j75c_020jvt_j50c_020jvt_j25c_020jvt_j20c_020jvt_SHARED_3j20c_020jvt_bgn282_pf_ftf_preselHZ99MAXMULT30XX0eta400XX2c20XX2c20_L13jJ40', l1SeedThresholds=['FSNOSEED']*5, groups=MultiBjetGroup+DevGroup),
    ]
    
    chains['MET'] = []
    
    chains['Bphysics'] = []
    
    chains['UnconventionalTracking'] = []
    
    chains['Combined'] = []
    
    chains['Beamspot'] += [
        ChainProp(name='EF_beamspot_trkFS_trkfast_BeamSpotPEB_L1All', l1SeedThresholds=['FSNOSEED'], stream=['BeamSpot'], groups=['RATE:BeamSpot','BW:BeamSpot']+DevGroup),
    ]
    
    chains['MinBias'] = []
    
    chains['Calib'] = []
    
    chains['Streaming'] = []
    
    chains['Monitor'] = [
        ChainProp(name='EF_timeburnerprocessing_L1All', l1SeedThresholds=['FSNOSEED'], stream=['DISCARD'], groups=['PS:NoHLTRepro','RATE:DISCARD','BW:DISCARD']+DevGroup),
    ]

    return chains


def setupMenu():

    chains = mc_menu.setupMenu()

    from AthenaCommon.Logging import logging
    log = logging.getLogger( __name__ )
    log.info('[setupMenu] going to add the Dev menu chains now')

    for sig,chainsInSig in getDevSignatures().items():
        chains[sig] += chainsInSig
    
    return chains
