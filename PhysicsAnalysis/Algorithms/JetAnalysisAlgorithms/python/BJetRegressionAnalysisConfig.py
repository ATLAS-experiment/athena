# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# AnaAlgorithm import(s):
from AnalysisAlgorithmsConfig.ConfigBlock import ConfigBlock, logCPAlgCfgBlock
from JetAnalysisAlgorithms.JetAnalysisConfig import (
    _parseJetCollection, _BJR_REF_PT, _BJR_REF_MASS)
import AthenaCommon.SystemOfUnits as Units


# The regression outputs, per jet radius. These are ABSOLUTE predictions in MeV,
# written by FlavorTagInference at derivation time. An empty mass entry means the
# model predicts the pT only and the jet mass is left alone.
_BJR_MODELS = {
    4:  {'pt': 'bJR4v01_pt',  'mass': ''},
    10: {'pt': 'bJR10v01_pt', 'mass': 'bJR10v01_mass'},
}

# The regression relies on tracking, so it is only defined inside the tracker
# acceptance. Jets beyond it always keep the standard calibration: gateMaxEta can
# tighten this limit but not widen it.
_BJR_MAX_ABS_ETA = 2.5

# Default kinematic range in which each regression is applied, on the calibrated
# jet. bJR10v01 is not supported below 200 GeV; it has no upper pT limit. None
# means no cut, and the regression for R=0.4 has no mass gate at all.
_BJR_GATE_DEFAULTS = {
    4:  {'minPt': 20.*Units.GeV,  'minMass': None,          'maxMass': None},
    10: {'minPt': 200.*Units.GeV, 'minMass': 40.*Units.GeV, 'maxMass': 600.*Units.GeV},
}


class BJetRegressionAnalysisConfig (ConfigBlock) :
    """the ConfigBlock for the b-jet energy regression

    Folds the b-jet energy regression into the jet four-momentum. The regression
    itself is evaluated in the derivation and stored as an absolute prediction;
    this schedules the algorithm that applies it on top of the standard
    calibration.

    Placement follows BJetCalib, which corrects the same physical effect. The
    block runs after flavour tagging and after the per-jet JVT and b-tagging
    efficiency scale factors, which are parametrised in jet pT and derived on
    standard-calibration jets, so they are evaluated on the standard jet. It runs
    before overlap removal, MET and the event-level scale-factor products, which
    therefore see the corrected jet.

    It also runs after the jet uncertainty algorithm, which is built inside the
    jet block. That ordering is what the design relies on: the regression output
    is an absolute number with no systematic dependence, so the relative
    uncertainties are evaluated on the standard calibrated jet and the regression
    is applied on top. The jet block prepares for this when its
    prepareBJetRegression option is set: it stores the calibrated kinematics the
    regression is referenced to, before the uncertainties, and adds the flat
    nuisance parameters covering the regression itself.
    """

    def __init__ (self) :
        super ().__init__ ()
        self.setBlockName('BJetRegression')
        # Ordering. Flavour tagging and the per-jet efficiency scale factors are
        # parametrised in jet pT and derived on standard-calibration jets, so they
        # must be evaluated before the jet moves. Each is its own named block,
        # separate from the event-level product that multiplies the per-jet values
        # after overlap removal, so these dependencies place this block after the
        # pT-dependent part and before the products, as for BJetCalib.
        self.addDependency('FTag', required=False)
        self.addDependency('FTagJetSF', required=False)
        self.addDependency('JvtWorkingPointSelectionConfig', required=False)
        self.addDependency('JvtWorkingPointEfficiencyConfig', required=False)
        self.addDependency('FJvtWorkingPointSelectionConfig', required=False)
        self.addDependency('FJvtWorkingPointEfficiencyConfig', required=False)
        # Not for ordering: pins BJetCalib ahead of us so the incompatibility
        # check in makeAlgs is deterministic.
        self.addDependency('BJetCalib', required=False)

        self.addOption ('containerName', '', type=str,
            noneAction='error',
            info="the name of the jet container to correct.",
            meta={'role':'containerRef'})
        self.addOption ('jetCollection', '', type=str,
            noneAction='error',
            info="the jet collection the container was built from, e.g. "
            "'AntiKt4EMPFlowJets'. Used to pick the regression model.")
        self.addOption ('jetPreselection', '', type=str,
            info="an optional selection restricting which jets are corrected, on "
            "top of the kinematic gate below. Unlike the gate it is read in each "
            "systematic variation, so it should not depend on the jet kinematics. "
            "The selections of the jet block itself are not applied here. Leave "
            "empty to correct every jet inside the gate.",
            meta={'role':'selection'})
        # The kinematic gate. It is evaluated on the calibrated jet before any
        # systematic variation, so a jet is regressed in every variation or in none.
        self.addOption ('gateMinPt', None, type=float,
            info=r"the minimum calibrated $p_\mathrm{T}$ (in MeV) of a corrected "
            "jet. The default is 20 GeV for R=0.4 and 200 GeV for R=1.0, below "
            "which bJR10v01 is not supported.")
        self.addOption ('gateMinMass', None, type=float,
            info="the minimum calibrated mass (in MeV) of a corrected jet, R=1.0 "
            "only. The default is 40 GeV.")
        self.addOption ('gateMaxMass', None, type=float,
            info="the calibrated mass (in MeV) at or above which a jet is not "
            "corrected, R=1.0 only. The default is 600 GeV.")
        self.addOption ('gateMaxEta', _BJR_MAX_ABS_ETA, type=float,
            info=r"jets at or beyond this $|\eta|$ are not corrected. It can be "
            "tightened but not raised above 2.5, the tracker acceptance the "
            "regression relies on. The default is 2.5.")
        self.addOption ('onlyDecorate', False, type=bool,
            info="whether to write the regression ratios but leave the jet "
            "four-momentum alone. For measuring the correction without "
            "perturbing the selection; the jet is unchanged, so the accepted "
            "sample matches an un-regressed run exactly.")

    def instanceName (self) :
        """Return the instance name for this block"""
        return self.containerName

    def makeAlgs (self, config) :

        # The muon-in-jet correction and the regression both account for the
        # energy carried out of the calorimeter by muons in b-hadron decays, so
        # running both double counts it. The BJetCalib dependency above guarantees
        # that block is configured before this one, so this check is reliable.
        if config.getAlgorithm ('BJetCalibAlg') is not None:
            raise ValueError (
                'BJetCalib and the b-jet energy regression both correct the jet '
                'for muons inside it and must not be combined. Enable one of '
                'them: either drop the BJetCalib block, or do not schedule '
                'BJetRegression.')

        logCPAlgCfgBlock.info (
            'BJetRegression: scheduling for %s, after flavour tagging and the '
            'per-jet JVT and b-tagging scale factors, which see the standard '
            'calibrated jet.', self.containerName)

        radius, jetInput, trim, hasBTag = _parseJetCollection (self.jetCollection)
        if radius not in _BJR_MODELS:
            raise ValueError (
                'no b-jet regression model for radius {0} (jet collection {1}); '
                'supported radii are {2}'.format (
                    radius, self.jetCollection, sorted (_BJR_MODELS)))
        model = _BJR_MODELS[radius]

        # The kinematic gate, resolved against the defaults for this radius.
        gate = dict (_BJR_GATE_DEFAULTS[radius])
        for key, option in (('minPt', 'gateMinPt'), ('minMass', 'gateMinMass'),
                            ('maxMass', 'gateMaxMass')):
            value = getattr (self, option)
            if value is None:
                continue
            if gate[key] is None:
                raise ValueError (
                    '{0} is set for {1}, but the regression for R=0.{2} has no {3} '
                    'gate'.format (option, self.containerName, radius,
                                   'mass' if 'Mass' in option else key))
            if value < 0:
                raise ValueError ('{0} must not be negative'.format (option))
            gate[key] = value
        if not (0 < self.gateMaxEta <= _BJR_MAX_ABS_ETA):
            raise ValueError (
                'gateMaxEta is {0}, but must be in (0, {1}]: the regression is '
                'not supported outside the tracker acceptance'.format (
                    self.gateMaxEta, _BJR_MAX_ABS_ETA))
        logCPAlgCfgBlock.info (
            'BJetRegression: correcting %s jets with calibrated pT >= %g GeV, '
            '|eta| < %g%s', self.containerName, gate['minPt'] / Units.GeV,
            self.gateMaxEta,
            '' if gate['minMass'] is None else
            ', {0:g} <= m < {1:g} GeV'.format (gate['minMass'] / Units.GeV,
                                              gate['maxMass'] / Units.GeV))

        # The jet block has to have stored the reference kinematics before its
        # uncertainties; without them there is nothing to form the ratio against.
        if config.getAlgorithm ('BJetRegressionReferenceAlg') is None:
            raise ValueError (
                'Jets.BJetRegression is scheduled for {0}, but the jet block was '
                'not configured with prepareBJetRegression=True, which stores the '
                'calibrated kinematics the regression is referenced to and adds '
                'its uncertainties. Set that option on the jet block.'.format (
                    self.containerName))

        # Fold the regression into the jet four-momentum. The ratio is formed
        # against the reference kinematics rather than the jet of the current
        # systematic, which would cancel that systematic's shift exactly; see
        # BJetRegressionAlg.h. The kinematic gate is applied inside the algorithm
        # on the reference kinematics, so it is the same in every variation. The
        # base selection of the container is left out on purpose: it is
        # evaluated per variation, and would switch the regression on and off.
        preselection = ''
        if self.jetPreselection:
            preselection = config.getFullSelection (self.containerName,
                                                    self.jetPreselection,
                                                    skipBase=True)
        logCPAlgCfgBlock.info ('BJetRegression: jet preselection for %s: "%s"',
                               self.containerName, preselection)
        alg = config.createAlgorithm ('CP::BJetRegressionAlg', 'BJetRegressionAlg')
        alg.jets = config.readName (self.containerName)
        alg.jetsOut = config.copyName (self.containerName)
        alg.jetPreselection = preselection
        alg.gateMinPt = gate['minPt']
        alg.gateMinMass = gate['minMass'] or 0.
        alg.gateMaxMass = gate['maxMass'] or 0.
        alg.gateMaxAbsEta = self.gateMaxEta
        alg.regressedPtName = model['pt']
        alg.regressedMassName = model['mass']
        alg.refPtDecoration = _BJR_REF_PT
        alg.refMassDecoration = _BJR_REF_MASS if model['mass'] else ''
        alg.massRatioDecorName = 'bjrMassRatio_%SYS%' if model['mass'] else ''
        alg.onlyDecorate = self.onlyDecorate

        # Re-decorate the jet energy. The jet block writes 'e' from the jet
        # four-momentum at the end of its own sequence, which is now BEFORE this
        # block, so that value would describe the pre-regression jet. Recompute it
        # here, under a distinct algorithm name. BJetCalib does the same thing for
        # the same reason. Large-R has no energy decoration, so nothing to do.
        if radius == 4 and not self.onlyDecorate:
            alg = config.createAlgorithm ('CP::AsgEnergyDecoratorAlg',
                                          'EnergyDecoratorBJR')
            alg.particles = config.readName (self.containerName)
