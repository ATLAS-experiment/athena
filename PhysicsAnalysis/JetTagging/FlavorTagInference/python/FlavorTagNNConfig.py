# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaCommon.Utils.unixtools import find_datafile
from PyUtils.TritonUtils import tritonModelName

from FlavorTagInference.FoldDecoratorConfig import FoldDecoratorCfg

from os.path import commonpath
from pathlib import PurePath
from warnings import warn
import json
import os
import re

# NNFiles argument is a list of paths to NN files.
#
# If the useTriton argument is True:
#    The function configures the NNSharingTritonSvc. It also constructs model name
#    for each of the requested file (using tritonModelName() function)
#    and saves it in the TritonModelsNames property of the service
#
# If the useTriton argument is False:
#    The function configures the NNSharingOnnxSvc
#
def addAndReturnSharingSvc(flags, useTriton, ca, NNFiles):
    if useTriton:
        svc = CompFactory.FlavorTagInference.NNSharingTritonSvc(
            'FTagNNSharingTritonSvc',
            TritonTimeout = flags.Triton.Timeout,
            TritonPort = flags.Triton.Port,
            TritonUrl = flags.Triton.Url,
            TritonUseSSL = flags.Triton.UseSSL,
            TritonBearer = flags.Triton.Token,
        )
        for fname in NNFiles:
            svc.TritonModelsNames += [f'{fname}:{tritonModelName(fname)}']
    else:
        svc = CompFactory.FlavorTagInference.NNSharingOnnxSvc('FTagNNSharingOnnxSvc')
    ca.addService(svc)
    return svc

def GNNToolCfg(flags, NNFile, useTriton=False, **options):
    acc = ComponentAccumulator()

    # this map lets us change the names of EDM inputs with respect to
    # the values we store in the saved NN
    remap = {}

    if '20221010' in NNFile and 'GN1' in NNFile:
        for aggragate in ['InnermostPixelLayer', 'NextToInnermostPixelLayer',
                          'InnermostPixelLayerShared',
                          'InnermostPixelLayerSplit']:
            remap[f'numberOf{aggragate}Hits'] = (
                f'numberOf{aggragate}Hits21p9')

    mkey = 'variableRemapping'
    options[mkey] = remap | options.get(mkey,{})

    # Due to AFT-726 some trigger configurations need custom default
    # values for the zero track cases. We're keeping this
    # conservative: zero track tags are considered light jets.
    #
    # Trigger GN1
    if '20220813trig' in NNFile:
        defout = {
            'GN120220813_pu': 1.0,
            'GN120220813_pb': 0.0,
            'GN120220813_pc': 0.0,
        }
    # trigger GN2
    elif '20240122trig' in NNFile:
        defout = {
            'pu': 0.6712538,
            'pb': 0.10002074,
            'pc': 0.22872543,
        }
    else:
        defout = {}
    defkey = 'defaultOutputValues'
    options[defkey] = defout | options.get(defkey, {})
    gnntool = CompFactory.FlavorTagInference.GNNTool(
        name='decorator',
        nnFile=NNFile,
        nnSharingService=addAndReturnSharingSvc(
            flags = flags,
            useTriton = useTriton, 
            ca = acc, 
            NNFiles=[NNFile],
        ),
        **options)

    acc.setPrivateTools(gnntool)

    return acc

def getStaticTrackVars(TrackCollection):
    # some things should not be declared as date dependencies: it will
    # make the trigger sad.
    #
    # In the case of tracking it's mostly static variables that are a
    # problem.
    static_track_vars = [
        'numberOfInnermostPixelLayerHits',
        'numberOfInnermostPixelLayerSharedHits',
        'numberOfInnermostPixelLayerSplitHits',
        'numberOfNextToInnermostPixelLayerHits',
        'numberOfPixelDeadSensors',
        'numberOfPixelHits',
        'numberOfPixelHoles',
        'numberOfPixelSharedHits',
        'numberOfPixelSplitHits',
        'numberOfSCTDeadSensors',
        'numberOfSCTHits',
        'numberOfSCTHoles',
        'numberOfSCTSharedHits',
        'chiSquared',
        'numberDoF',
        'qOverP',
    ]
    return [f'{TrackCollection}.{x}' for x in static_track_vars]


# name of a flag we use in a few places
NONZERO_TRACKS = 'nonzeroTracks'

def FlavorTagNNCfg(
        flags,
        JetCollection,
        TrackCollection,
        NNFile,
        BTaggingCollection=None,
        FlipConfig="STANDARD",
        useTriton=False,
        variableRemapping={}):
    
    if BTaggingCollection is not None:
        warn('BTaggingCollection is deprecated, use JetCollection instead',
             stacklevel=2)
    if JetCollection is None:
        raise ValueError(
            'JetCollection is required,'
            f' {BTaggingCollection=}, {JetCollection=}'
        )
    
    tp_assoc = 'BTagTrackToJetAssociator'
    ip_assoc = 'TracksForBTagging'
    variableRemapping.setdefault(tp_assoc, ip_assoc)
    FTI = CompFactory.FlavorTagInference
    alg = FTI.JetTagDecoratorAlg

    acc = ComponentAccumulator()

    NNFile_extension = NNFile.split(".")[-1]
    nn_opts = dict(
        NNFile=NNFile,
        flipTagConfig=FlipConfig,
        variableRemapping=variableRemapping
    )

    if NNFile_extension == "onnx":
        nn_name = NNFile.replace("/", "_").replace(".onnx", "")
        nn_opts["defaultZeroTracks"] = True
        decorator = acc.popToolsAndMerge(GNNToolCfg(flags, useTriton=useTriton, **nn_opts))
    else:
        raise ValueError("FlavorTagNNCfg: Wrong NNFile extension. Please check the NNFile argument")

    name = '_'.join(['FtagNN', nn_name.lower(), JetCollection])

    # Ensure different names for standard and flip taggers
    if FlipConfig != "STANDARD":
        name = name + FlipConfig

    veto_list = getStaticTrackVars(TrackCollection)

    decorAlg = alg(
        name=name,
        container=JetCollection,
        constituentContainer=TrackCollection,
        decorator=decorator,
        undeclaredReadDecorKeys=veto_list,
    )

    # -- create the association algorithm
    acc.addEventAlgo(decorAlg)

    return acc


def MultifoldGNNCfg(
        flags,
        JetCollection,
        TrackCollection,
        nnFilePaths,
        BTaggingCollection=None,
        FlipConfig="STANDARD",
        remapping={},
        useBTaggingObject=None,
        tag_requirements=set(),
        foldHashName='jetFoldRankHash',
        electrons='',
        muons='',
        suffix='',
        dependencies=None,
        defaultOutputValues=None,
        useTriton=False,
):
    """Schedule a (multifold) GNN tagger on a jet collection.

    Parameters
    ----------
    dependencies : set[str] | None, optional
        Dependency modifiers of the tagger, as returned by
        getDependencySet. The lepton containers the tagger reads and the
        cone-matched muon remapping are taken from this set, unless they
        are given explicitly.
    defaultOutputValues : dict[str, dict[str, float]] | None, optional
        Output values to use when the tagger can't run, keyed by NN
        path. These take precedence over the defaults stored for
        deployed models, and are the way to set them for a model that
        isn't deployed yet.
    """

    remapping = dict(remapping)
    if dependencies:
        electrons = electrons or ('Electrons' if 'E' in dependencies else '')
        muons = muons or (
            'Muons' if 'M' in dependencies or 'MC' in dependencies else '')
        if 'MC' in dependencies:
            remapping.setdefault('FTagMuons', 'FTagMuonsConeMatched')

    common = commonpath(nnFilePaths)
    nn_name = '_'.join(PurePath(common).with_suffix('').parts)
    algname = 'FtagNN_{jc}_{tc}_{nn}_{fc}{dz}'.format(
        jc=JetCollection,
        tc=TrackCollection,
        nn=nn_name,
        fc=FlipConfig,
        dz=suffix,
    )

    default_zero_tracks = NONZERO_TRACKS in tag_requirements
    veto_list = getStaticTrackVars(TrackCollection)

    acc = ComponentAccumulator()


    FTI = CompFactory.FlavorTagInference
    if JetCollection is None:
        raise ValueError(
            'jet collection is required,'
            f' {BTaggingCollection=}, {JetCollection=}' )
    if BTaggingCollection is not None:
        warn('BTaggingCollection is deprecated,'
             ' use JetCollection instead', stacklevel=2)
    # we don't remove this outright because it will complicate
    # sweeping between branches.
    if useBTaggingObject is not None:
        warn(f'the option {useBTaggingObject=} is deprecated', stacklevel=2)

    tp_assoc = 'BTagTrackToJetAssociator'
    ip_assoc = 'TracksForBTagging'
    remapping.setdefault(tp_assoc, ip_assoc)
    algname += '_Jet'
    container = JetCollection

    toolargs = dict(
        flipTagConfig=FlipConfig,
        variableRemapping=remapping,
        nnSharingService=addAndReturnSharingSvc(
            flags = flags,
            useTriton = useTriton,
            ca = acc, 
            NNFiles=nnFilePaths,
        ),
        defaultZeroTracks=default_zero_tracks,
    )

    # Don't bother scheduling the multifold config if there's only
    # one.  This is arguably uglier than using multifold for
    # everything, but groomed jets currently don't have a jetRankHash,
    # and also don't use multifold (for now). So doing it this way
    # lets us support large-R and small-R jets in the same function.
    path_defaults = _defaultsFromPaths(nnFilePaths) | (defaultOutputValues or {})

    if len(nnFilePaths) == 1:
        nn_filepath = nnFilePaths[0]
        Tool = CompFactory.FlavorTagInference.GNNTool

        bonusargs = dict(
            name='unifold',
            nnFile=nn_filepath,
        )
        if nn_filepath in path_defaults:
            bonusargs['defaultOutputValues'] = path_defaults[nn_filepath]

    else:
        Tool = CompFactory.FlavorTagInference.MultifoldGNNTool
        bonusargs = dict(
            name='multifold',
            nnFiles=nnFilePaths,
            foldHashName=foldHashName,
            perFoldDefaultOutputValues=path_defaults,
        )
        acc.merge(
            FoldDecoratorCfg(
                flags,
                jetCollection=JetCollection
            )
        )

    acc.addEventAlgo(
        FTI.JetTagDecoratorAlg(
            name=algname,
            container=container,
            constituentContainer=TrackCollection,
            electronContainer=electrons,
            muonContainer=muons,
            muonTrackContainer='InDetTrackParticles' if muons else '',
            decorator=Tool(**toolargs, **bonusargs),
            undeclaredReadDecorKeys=veto_list,
        )
    )

    return acc


def _defaultsFromPaths(nn_paths):
    # these are the values GN2v01 has with zero tracks, see discussion
    # on AFT-726
    gn2v01_fold_defaults = [
        {
            'GN2v01_pb':  0.008461162,
            'GN2v01_pc':  0.013391991,
            'GN2v01_pu':  0.266699642,
            'GN2v01_ptau': 0.711447179,
        },
        {
            'GN2v01_pb':  0.008416064,
            'GN2v01_pc':  0.012780965,
            'GN2v01_pu':  0.266321003,
            'GN2v01_ptau': 0.712482035,
        },
        {
            'GN2v01_pb':  0.008398464,
            'GN2v01_pc':  0.013321628,
            'GN2v01_pu':  0.265400767,
            'GN2v01_ptau': 0.712879181,
        },
        {
            'GN2v01_pb':  0.008461761,
            'GN2v01_pc':  0.012895554,
            'GN2v01_pu':  0.265607148,
            'GN2v01_ptau': 0.713035464,
        }
    ]

    # flavour fractions of jets without tracks in Run 4 ttbar
    GN2HLv01_fold_defaults = [
        {
            'GN2HLv01_pb':  0.0466,
            'GN2HLv01_pc':  0.0460,
            'GN2HLv01_pu':  0.8200,
            'GN2HLv01_ptau':  0.0874,
        }
    ]

    defaults = {}
    fold_re = re.compile('network_fold([0-9]+)')
    for path in nn_paths:
        if '/GN2v01/' in path:
            fold = int(fold_re.search(path).group(1))
            defaults[path] = gn2v01_fold_defaults[fold]
        if '/GN2HL/' in path:
            defaults[path] = GN2HLv01_fold_defaults[0]
    return defaults


# Opt-in small-R taggers (BTagging.OptInSmallRTaggers: .json paths, one model
# each; see resolveOptInSmallRTaggers) run on this collection only. GN3Large
# ships as FlavorTagInference/GN3Large.json.
OPT_IN_SMALL_R_JET_COLLECTION = 'AntiKt4EMPFlowJets'

# keys of an opt-in tagger .json file, all required
OPT_IN_TAGGER_KEYS = frozenset({'name', 'path', 'dependencies', 'outputs', 'flip'})


def _findOptInTaggerFile(entry: str) -> str:
    """The path of the .json file ``entry`` of BTagging.OptInSmallRTaggers.

    An existing local path (absolute or relative to the cwd) is used as
    it is, otherwise the file is looked up on DATAPATH with find_datafile
    (the files shipped with atlas_install_data).
    """
    if os.path.isfile(entry):
        return entry
    resolved = find_datafile(entry)
    if not resolved:
        raise FileNotFoundError(
            f'BTagging.OptInSmallRTaggers: file {entry!r} not found (not a'
            ' local path, not on DATAPATH)')
    return resolved


def _loadOptInTagger(entry: str) -> dict:
    """The tagger held by the .json file ``entry`` of BTagging.OptInSmallRTaggers.

    The file holds exactly one dict with the keys OPT_IN_TAGGER_KEYS;
    every error names the file.
    """
    where = f'BTagging.OptInSmallRTaggers: file {entry!r}'
    with open(_findOptInTaggerFile(entry)) as f:
        try:
            spec = json.load(f)
        except json.JSONDecodeError as err:
            raise ValueError(f'{where}: invalid JSON: {err}') from err
    if not isinstance(spec, dict) or set(spec) != OPT_IN_TAGGER_KEYS:
        raise ValueError(
            f'{where}: expected one dict with exactly the keys'
            f' {sorted(OPT_IN_TAGGER_KEYS)}, got {spec!r}')
    name, path, deps, outputs, flip = (
        spec[k] for k in ('name', 'path', 'dependencies', 'outputs', 'flip'))
    if not isinstance(name, str) or not re.fullmatch(r'[A-Za-z0-9]+', name):
        raise ValueError(f'{where}: name {name!r} must be a str matching [A-Za-z0-9]+')
    if not isinstance(path, str) or not path.endswith('.onnx'):
        raise ValueError(f'{where}: path {path!r} must be a str ending in .onnx')
    if not isinstance(deps, list) or not all(isinstance(d, str) for d in deps):
        raise ValueError(f'{where}: dependencies {deps!r} must be a list of str')
    if (not isinstance(outputs, list) or not outputs
            or not all(isinstance(o, str) for o in outputs)):
        raise ValueError(f'{where}: outputs {outputs!r} must be a non-empty list of str')
    if not isinstance(flip, bool):
        raise ValueError(f'{where}: flip {flip!r} must be a bool')
    return {'name': name, 'path': path, 'dependencies': set(deps),
            'outputs': list(outputs), 'flip': flip}


def resolveOptInSmallRTaggers(specs) -> list[dict]:
    """Resolve the BTagging.OptInSmallRTaggers flag into tagger definitions.

    ``specs`` is a list of .json file paths, e.g.
    ``['FlavorTagInference/GN3Large.json']``. An existing local path
    (absolute or relative to the cwd) is used as it is, otherwise the
    file is looked up on DATAPATH with find_datafile (package data
    installed with atlas_install_data). Each file holds exactly one
    dict with the keys ``name`` (the output prefix of the model,
    [A-Za-z0-9]+), ``path`` (PathResolver calibration path of the .onnx
    file), ``dependencies`` (modifiers, see getDependencySet),
    ``outputs`` (the names the model writes after ``<name>_``) and
    ``flip`` (schedule the SimpleFlip variant). Returns one new dict per
    file, in order, with ``dependencies`` a set and ``outputs`` a list.
    """
    if not isinstance(specs, list):
        raise TypeError(
            'BTagging.OptInSmallRTaggers: expected a list of .json file'
            f' paths, got {specs!r}')
    taggers = []
    for entry in specs:
        if not isinstance(entry, str):
            raise TypeError(
                'BTagging.OptInSmallRTaggers: every entry is the path of a'
                f' .json file, got {entry!r}')
        taggers.append(_loadOptInTagger(entry))
    names = [t['name'] for t in taggers]
    if len(set(names)) != len(names):
        raise ValueError(
            'BTagging.OptInSmallRTaggers: a model name is selected more than'
            f' once: {sorted({n for n in names if names.count(n) > 1})}')
    return taggers


def getDependencySet(tagger_name: str, override: set[str] | None = None) -> set[str]:
    """Return the dependency modifier set for a given tagger.

    The tagger naming convention encodes which additional physics inputs
    or decorations are required to run a particular flavour-tagging model.
    This function translates the tagger name into the corresponding set
    of dependency modifier characters.

    Each modifier indicates that certain reconstructed objects or
    decorations must be available in the event before the tagger can run.

    The currently defined modifier characters are:

    - ``X`` : Xbb-style tagger for large-R jets.
    - ``L`` : Track-Lepton decoration (generic lepton-related information).
    - ``E`` : Electron inputs associated to the jet.
    - ``M`` : Muon inputs associated to the jet.
    - ``MC``: Muon inputs associated to the jet based on cone-matching
    - ``P`` : Pflow inputs associated to the jet
    - ``R`` : Jet-calibration decorators for regression inputs

    ``P`` needs no algorithm of its own, the pflow inputs are already
    there, so it has no entry in ``TaggerDependenciesCfg``.

    Parameters
    ----------
    tagger_name : str
        Name of the flavour-tagging model (e.g. ``"GN3EPCLV01"``).
    override : set[str] | None, optional
        Override the hardcoded list of tagger names and dependencies
        and simply return the set which is provided here. This is a
        dev option and should not be used in the main inference.
        By default None

    Returns
    -------
    set[str]
        Set of dependency modifier characters describing the inputs
        required by the tagger.

    Raises
    ------
    KeyError
        If the provided ``tagger_name`` is not present in the internal
        tagger dependency registry.
    """

    # Check for override, an empty set means "no dependencies"
    if override is not None:
        return override

    # Define the dependencies of each tagger in a dict
    tagger_dep_dict: dict[str, set[str]] = {
        # Small-R jet taggers
        "GN2v01": {},
        "GN3MuonsV00": {"L"},
        "GN3PflowV00": {"P"},
        "GN3PflowMuonsV00": {"L"},
        "GN3PflowMuonsChargeV00": {"L"},
        "GN3PflowMuonsElectronsHybridV00": {"L", "E"},
        "GN3V01": {"L", "E"},
        "GN3EPCLV01": {"E", "L"},
        "GN3V03": {"E", "M", "P"},

        # Small-R jet regression
        "bJR4v01": {"E", "L", "MC", "R"},

        # Run 4 small-R jet taggers
        "GN2HL": {},

        # The legacy SV1 likelihood, which reads only jet decorations
        "SV1": {},
        "SV1HL": {},

        # Large-R jet taggers
        "GN2Xv02": {"X", "L"},
        "GN2XTauV00": {"X", "L"},
        "GN3XV00": {"X"},
        "GN3XPV01": {"X"},
        "tautauJRv00": {"X", "L"},  # H->tautau truth-subjet regressor (tracks+flow, needs leptonID)
    }

    if tagger_name not in tagger_dep_dict:
        available = ", ".join(sorted(tagger_dep_dict))
        raise KeyError(
            f"Unknown tagger '{tagger_name}'. Available taggers are: {available}\n\n"
            "Please check the name and add the tagger to the dict in getDependencySet "
            "if it is a newly deployed tagger!"
        )
    return tagger_dep_dict[tagger_name]


# Calibration scale decorated by the 'R' tagger dependency.
REGRESSION_CALIBRATION_SCALE = 'EtaJES_GSC'

_parent_collections = {
    'AntiKt10UFOCSSKSoftDropBeta100Zcut10Jets': 'AntiKt10UFOCSSKJets'
}


def resolveTaggerName(dirname: str, networks: dict) -> str:
    """
    Resolve a canonical tagger name for dependency bookkeeping.

    Uses an explicit override from ``networks`` when present, otherwise
    falls back to path-based inference. For CalibArea regressions this
    extracts names like ``bJR4v01`` from the model filename.
    """
    if tagger_name := networks.get("tagger_name"):
        return tagger_name

    calibarea_match = re.compile('.*/CalibArea(-[0-9]{2}){3}/.*').match(dirname)
    if calibarea_match:
        for fold_path in networks['folds']:
            match = re.search(r'(bJR\d+v\d+(?:Ext)?)', fold_path)
            if match:
                return match.group(1)

    return dirname.split('/')[-2]


def getFlipConfigs(nn_path: str) -> list[str]:
    """
    Schedule NN-based IP 'flip' taggers.

    FlipConfig is "STANDARD" by default. The flip variants invert the sign
    of the track impact parameters, and "NEGATIVE_IP_ONLY" additionally
    keeps only the tracks with a negative one. See FlipTagEnums.h.

    Returns a list of flip configurations, or [] for things we don't flip.
    """
    nn_path = nn_path.lower()

    #flipping of DL1r with 2019 taggers does not work at the moment
    if (('dl1d' in nn_path) or ('dl1r' in nn_path and '201903' not in nn_path)):
        return ['FLIP_SIGN']
    if 'rnnip' in nn_path or 'dips' in nn_path:
        return ['NEGATIVE_IP_ONLY']
    if 'gn1' in nn_path or 'gn2' in nn_path or 'gn3' in nn_path:
        return ['SIMPLE_FLIP']
    else:
        return []


def TaggerDependenciesCfg(
        flags,
        taggerName: str,
        jetCollection: str,
        dependencies: set[str] | None = None,
) -> ComponentAccumulator:
    """
    Add the algorithms a tagger needs to read all of its inputs.

    Parameters
    ----------
    flags : ConfigFlags
        The configuration flags.
    taggerName : str
        Canonical tagger name, used to look up the dependency set.
    jetCollection : str
        The name of the jet collection the algorithms are applied to.
    dependencies : set[str] | None, optional
        Dependency modifiers to use instead of the ones registered for
        taggerName, see getDependencySet. Meant for models which aren't
        deployed yet.

    Returns
    -------
    ComponentAccumulator
        An accumulator containing the algorithms the tagger depends on.
    """
    # imported here so that clients which only configure the networks
    # don't pull in the packages these algorithms live in
    from FlavorTagDiscriminants.FTagElectronAssociationConfig import (
        FTagElectronAssociationCfg,
    )
    from FlavorTagDiscriminants.FTagMuonAssociationConfig import (
        FTagMuonAssociationCfg,
    )
    from FlavorTagDiscriminants.TrackLeptonConfig import (
        TrackLeptonDecorationCfg,
    )
    from JetCalibTools.JetCalibrationDecoratorConfig import (
        JetCalibrationDecoratorCfg,
    )
    from JetTagDerivationUtils.CopyJetParentInfoConfig import (
        CopyJetParentInfoCfg,
    )

    acc = ComponentAccumulator()

    modset = getDependencySet(taggerName, dependencies)

    if "L" in modset:
        acc.merge(TrackLeptonDecorationCfg(flags))
    if "E" in modset:
        acc.merge(FTagElectronAssociationCfg(
            flags,
            jetCollection=jetCollection,
        ))
    if "M" in modset:
        acc.merge(FTagMuonAssociationCfg(
            flags,
            jetCollection=jetCollection,
        ))
    if "MC" in modset:
        acc.merge(FTagMuonAssociationCfg(
            flags,
            jetCollection=jetCollection,
            doConeMatching=True,
        ))
    if "R" in modset:
        is_data = not flags.Input.isMC
        calib_sequence = (
            'JetArea_Residual_EtaJES_GSC_Insitu' if is_data
            else 'JetArea_Residual_EtaJES_GSC'
        )
        config_file = 'PreRec_R22_PFlow_ResPU_EtaJES_GSC_February23_230215.config'
        calib_kwargs = {}
        # Assume CustomVtx jets only used in Hgamma context
        if 'EMPFlowCustomVtx' in jetCollection:
            calib_kwargs['calibJetCollection'] = 'AntiKt4EMPFlow'
            calib_kwargs['rhoKey'] = 'Kt4EMPFlowCustomVtxEventShape'
            calib_kwargs['pvKey'] = 'HggPrimaryVertices'
        acc.merge(JetCalibrationDecoratorCfg(
            flags,
            jetCollection=jetCollection,
            configFile=config_file,
            calibSequence=calib_sequence,
            calibArea='00-04-83',
            calibrationScale=REGRESSION_CALIBRATION_SCALE, # For labeling the decorator
            isData=is_data,
            **calib_kwargs,
        ))
    if "X" in modset:
        acc.merge(
            CopyJetParentInfoCfg(
                flags,
                jetCollection,
                parents=_parent_collections[jetCollection]
            )
        )
    return acc


def PassThroughModelCfg(flags, JetCollection,
                        TrackCollection='InDetTrackParticles',
                        variableRemapping=None,
                        electrons='Electrons',
                        muons='',
                        caloClusters='CaloCalTopoClusters',
                        jsonPath=None,
                        nameSuffix=''):
    """Configure a pass-through model for jet and constituent variables.

    jsonPath: PathResolver-resolvable path (relative to DATAPATH) or an
    absolute path to the PassThrough JSON. If falsy (None/""), returns
    an empty ComponentAccumulator.  Callers must pass the path
    explicitly; the derivation config owns which JSON to use (e.g.
    FTAG1LITE's small-R vs large-R).

    The JSON may specify scalar jet_variables and/or constituent
    variables (tracks, electrons, muons, flows). Constituent loading
    uses the existing GNN loader infrastructure (TracksLoader,
    ElectronsLoader, MuonsLoader, FlowElementsLoader).

    nameSuffix: appended to the svc/tool/alg names so more than one
    instance can be scheduled for the same jet collection.

    variableRemapping: dict mapping default link names to actual names,
        e.g. {"BTagTrackToJetAssociator": "GhostTrack",
               "FTagElectrons": "GhostFTagSelectedElectrons",
               "FTagMuons": "GhostFTagMuons"}
    """
    json_path = jsonPath
    if not json_path:
        return ComponentAccumulator()

    acc = ComponentAccumulator()
    FTI = CompFactory.FlavorTagInference

    remap = variableRemapping or {}

    # Unique svc/tool names per jet collection so multiple instances
    # can coexist (e.g. small-R + large-R running side-by-side).
    svc = FTI.PassThroughModelSvc(
        f'FTagPassThroughSvc_{JetCollection}{nameSuffix}',
        JsonFile=json_path,
        VariableRemapping=remap,
    )
    acc.addService(svc)

    tool = FTI.GNNTool(
        name=f'passthrough_decorator_{JetCollection}{nameSuffix}',
        nnFile='passthrough',
        nnSharingService=svc,
        variableRemapping=remap,
    )

    acc.addEventAlgo(
        FTI.JetTagDecoratorAlg(
            name=f'FtagPassThrough_{JetCollection}{nameSuffix}_Jet',
            container=JetCollection,
            constituentContainer=TrackCollection,
            electronContainer=electrons,
            muonContainer=muons,
            muonTrackContainer='InDetTrackParticles' if muons else '',
            caloClusterContainer=caloClusters,
            decorator=tool,
        )
    )

    return acc
