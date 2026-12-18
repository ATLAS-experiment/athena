# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from TrigHLTJetHypo.RepeatedConditionParams import RepeatedConditionParams
from TrigHLTJetHypo.HelperConfigToolParams import HelperConfigToolParams
from TrigHLTJetHypo.ConditionDefaults import defaults
from TrigHLTJetHypo.make_treevec import make_treevec
from TrigHLTJetHypo.prefilter_maxmult import etaRangeAbbrev

import re

# HZ<WP>XX<N><region><pt>, optionally followed by an explicit XX<lo>eta<hi>
# range that overrides the region letter
pattern_hitz = r'^HZ(?P<WP>\d+)XX(?P<N>\d+)(?P<region>[jacf])(?P<ptlo>\d*)(XX(?P<etalo>\d+)eta(?P<etahi>\d+))?$'
rgx_pattern = re.compile(pattern_hitz)


def get_kin_args_from_matchdict(groupdict):
    """ Get kinematic cuts on jets for HitZ MLPL hypo """

    if not groupdict['ptlo']:  # then default filtering for pt
        groupdict['ptlo'] = '20'
        groupdict['pthi'] = ''

    condargs = []
    vals = defaults('pt',
                    groupdict['ptlo'],
                    '')  # will be assigned default value
    condargs.append(('pt', vals))

    if groupdict['etahi']:
        etalo, etahi = groupdict['etalo'], groupdict['etahi']
    else:
        etalo, etahi = etaRangeAbbrev[groupdict['region']].split('eta')
    vals = defaults('eta', etalo, etahi)
    condargs.append(('eta', vals))

    return condargs

def get_mult_args_from_matchdict(groupdict):
    """Get jet multiplicity for HitZ MLPL hypo """

    if not groupdict['N']:
        raise ValueError('HitZ scenario requires a pre-defined jet multiplicity.')

    condargs = []

    vals = defaults('dipz_njet', lo = groupdict['N'], hi = groupdict['N'])
    condargs.append(('dipz_njet', vals))

    return condargs

def get_hitz_mlpl_from_matchdict(groupdict, njets):
    """Get HitZ WP, capacity (njets) and decorator names"""

    if not groupdict['WP'] :
        raise ValueError('HitZ scenario requires a pre-defined working point cut on MLPL.')

    condargs = []

    vals = defaults('dipz_mlpl', lo = groupdict['WP']) # Note: scale factor of -0.1 applied by default
    vals['decName_z']='HitZ_z0'
    # the regression writes the standard deviation itself; the condition
    # forms sigma^2 and -2*log(sigma) from it, so no extra decoration is needed
    vals['decName_sigma']='HitZ_z0_sigma'
    vals['sigmaIsStdDev']=True
    vals['capacity']=njets

    condargs.append(('dipz_mlpl', vals))

    return condargs


def scenario_hitz(scenario, chainPartInd):
    """calculate the parameters needed to generate a hypo helper config AlgTool
    starting from a the hypoScenario which appears in the chainname for
    a HitZ mlpl condition. The likelihood is the DIPZ one, evaluated on the
    hit-based per-jet z regression instead of the track-based one. """

    assert scenario.startswith('HZ'),\
        'routing error, module %s: bad scenario %s' % (__name__, scenario)

    m = rgx_pattern.match(scenario)

    assert m is not None, \
        'scenario_hitz.py - regex part %s does not match scenario %s' % (
            pattern_hitz, scenario)

    groupdict = m.groupdict()

    # list for the repeatedCondition parameters, FilterParams and their indices
    # needed for the HelperConfigToolParams
    repcondargs = []
    filterparams = []
    filterparam_inds = []

    # treeVec is [0, 0, 1] handle non-root nodes here

    ## Get kinematic cuts, number of jets, HitZ cut, ...
    condargs_kin = get_kin_args_from_matchdict(groupdict)
    chooseN = float(get_mult_args_from_matchdict(groupdict)[0][1]['min'])
    condargs = get_hitz_mlpl_from_matchdict(groupdict, str(chooseN))

    ## HitZ condition for N jets
    repcondargs.append(RepeatedConditionParams(tree_id=2,
                                               tree_pid=1,
                                               multiplicity=1,
                                               chainPartInd=chainPartInd,
                                               condargs=condargs))
    filterparam_inds.append(-1) # no filter

    # N jet: single jet condition with multiplicity N
    repcondargs.append(RepeatedConditionParams(tree_id=1,
                                           tree_pid=0,
                                           multiplicity=int(chooseN),
                                           chainPartInd=chainPartInd,
                                           condargs=condargs_kin))
    filterparam_inds.append(-1)

    # treevec[i] gives the tree_id of the parent of the
    # node with tree_id = i
    treevec = make_treevec(repcondargs)
    assert treevec == [0, 0, 1]

    assert len(repcondargs) == len(filterparam_inds)


    helper_params = HelperConfigToolParams(treevec=treevec,
                                           repcondargs=repcondargs,
                                           filterparams=filterparams,
                                           filterparam_inds=filterparam_inds)

    return [helper_params]  # a list with one entry per FastReduction tree
