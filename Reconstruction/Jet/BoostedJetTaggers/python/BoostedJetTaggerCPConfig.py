# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Configuration of the boosted jet taggers (q/g, W/Z, top) in the CP algorithm style:
the WP decision with CP::JSSTaggerSelectionTool, from YAML tagger configurations.
"""
## *********************************************
from AnaAlgorithm.DualUseConfig import isAthena
if not isAthena:
    ## If in AnalysisBase and not in Athena, import JetAnalysisCommon
    ## which will set-up replacement for some Athena modules and allow standard jet config to be invoked.
    ## IMPORTANT:  1st import (and define) AlgSequence
    import AnaAlgorithm.AlgSequence # noqa: F401
    import JetRecConfig.JetAnalysisCommon # noqa: F401
## *********************************************
from AthenaConfiguration.ComponentFactory import CompFactory
from JetToolHelpers.HelperConfig import HistoInputCfg, FuncInputCfg


def findCalibFile(path):
    from PathResolver import PathResolver
    full_path = PathResolver.FindCalibFile(path)
    if not full_path:
        raise RuntimeError(f"Could not find calib file: {path}")
    return full_path


def readTaggerConfig(path):
    """Read a BJT tagger config file in YAML format."""
    import yaml
    with open(findCalibFile(path)) as f:
        cfg = yaml.safe_load(f)
    if not isinstance(cfg, dict):
        raise RuntimeError(f"Error while reading config file: {path}")
    for key in ("DecorationName", "JetPtMin", "JetPtMax", "JetEtaMax", "Selection"):
        if key not in cfg:
            raise ValueError(f"No {key} found in {path}")
    return cfg


def _wpSettings(cfg, configFile):
    """The WPs of the tagger, shared by the selection and the SFs: (validWPs, WP).

    Given at the top level of the YAML: validWPs for several WPs in one file, or WP for
    a file with one WP.
    """
    validWPs = [str(wp) for wp in cfg.get("validWPs", [])]
    WP = str(cfg["WP"]) if cfg.get("WP") is not None else None
    if validWPs and WP is not None:
        raise ValueError(f"{configFile}: give either validWPs or WP, not both")
    return validWPs, WP


def _runName(flags):
    """'run2', 'run3', ... used for the {run} placeholder in file names."""
    return flags.GeoModel.Run.value.lower()


def resolveWP(cfg, configFile, WP=None):
    """Working point: from the caller for multi WP files, from the YAML otherwise."""
    validWPs, fileWP = _wpSettings(cfg, configFile)
    WP = str(WP) if WP not in (None, "") else None

    if validWPs:
        if WP is None or WP not in validWPs:
            raise ValueError(f"{configFile} needs a WP. Valid WPs are: {', '.join(validWPs)}")
    else:
        if fileWP is None:
            raise ValueError(f"{configFile} has neither validWPs nor WP")
        if WP is not None and WP != fileWP:
            raise ValueError(f"{configFile} is for WP {fileWP}, but WP={WP} was requested")
        WP = fileWP
    return WP


def taggerDecorations(cfg, WP):
    """Decoration names of the tagger WP selection."""
    wp_suffix = f"{WP}WP"
    dec_name = cfg["DecorationName"]
    prefix = "_".join(p for p in (dec_name, wp_suffix) if p)
    return {
        "prefix":        prefix,
        "score":         cfg.get("ScoreDecorationName", f"{dec_name}_ConstScore"),
        "tagged":        f"{prefix}_Tagged",
        "validKinRange": f"{prefix}_ValidKinRange",
        "passScore":     f"{prefix}_PassScore",
    }


def _funcParams(sel, validWPs, WP, configFile):
    """FuncInput parameters of the score cut for one WP."""
    params = dict(sel["funcParamsWP"])
    perWP = params.pop("perWP", None)

    if perWP is None:
        if len(validWPs) > 1:
            raise ValueError(f"{configFile} lists several validWPs, so funcParamsWP needs a "
                             "perWP section with the parameters of each WP")
        return params

    perWP = {str(wp): wpParams for wp, wpParams in perWP.items()}
    if validWPs and set(perWP) != set(validWPs):
        raise ValueError(f"{configFile}: the WPs in funcParamsWP.perWP ({', '.join(sorted(perWP))}) "
                         f"differ from validWPs ({', '.join(validWPs)})")
    if WP not in perWP:
        raise ValueError(f"{configFile}: no funcParamsWP.perWP entry for WP {WP}")
    params.update(perWP[WP])
    return params


def cutReaderFromConfig(flags, cfg, WP, configFile=""):
    """Score cut reader, histogram or function, depending on what the YAML provides."""
    sel = cfg["Selection"]
    has_histo = "histoParamsWP" in sel
    has_func = "funcParamsWP" in sel
    if has_histo == has_func:
        raise ValueError("Config must contain exactly one of histoParamsWP or funcParamsWP")

    if has_histo:
        histoParams = dict(sel["histoParamsWP"])
        return HistoInputCfg(flags, "histo2D",
                             inputFile = findCalibFile(sel["fileWP"].format(run=_runName(flags))),
                             histName  = histoParams.pop("histNameBase") + f"{WP}WP",
                             **histoParams)

    validWPs, _ = _wpSettings(cfg, configFile)
    return FuncInputCfg(flags, "func1D", **_funcParams(sel, validWPs, WP, configFile))


def JSSTaggerToolFromConfigFile(flags, configFile, WP=None, jetContainer=None, name=None):
    """Return a CP::JSSTaggerSelectionTool configured from a YAML tagger config. WP is required"""
    cfg = readTaggerConfig(configFile)
    WP = resolveWP(cfg, configFile, WP)
    decorations = taggerDecorations(cfg, WP)

    import logging
    logging.getLogger("BoostedJetTaggerCPConfig").info(
        f"Tagger configuration {configFile}, WP {WP}, decorations prefix {decorations['prefix']}")

    tool = CompFactory.CP.JSSTaggerSelectionTool(
        name or f"{decorations['prefix']}_selTool",
        JetContainer      = jetContainer,
        ScoreName         = decorations["score"],
        TaggedName        = decorations["tagged"],
        ValidKinRangeName = decorations["validKinRange"],
        PassScoreName     = decorations["passScore"],
        JetPtMin          = cfg["JetPtMin"],
        JetPtMax          = cfg["JetPtMax"],
        JetEtaMax         = cfg["JetEtaMax"],
        CutReader         = cutReaderFromConfig(flags, cfg, WP, configFile),
    )

    return tool, decorations
