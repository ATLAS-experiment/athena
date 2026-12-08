# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory


def TgcCoincidenceWindowCondAlgCfg(
    flags,
    name="L1Muon.L1TGC.TgcCoincidenceWindowCondAlg",
    **kwargs
):
    """Coincidence windows from the local JSON file JSONFile. Reading them
    from the DB folder ReadKey is not implemented yet."""
    result = ComponentAccumulator()

    jsonFile = kwargs.get("JSONFile", "")
    if not jsonFile:
        raise ValueError("JSONFile (local file) must be set")
    import os
    if not os.path.isfile(jsonFile):
        raise RuntimeError(f"Cannot find the local file {jsonFile}")

    result.addCondAlgo(
        CompFactory.L1Muon.L1TGC.TgcCoincidenceWindowCondAlg(name, **kwargs))
    return result


def TgcWireLutCondAlgCfg(
    flags,
    name="L1Muon.L1TGC.TgcWireLutCondAlg",
    **kwargs
):
    """Wire LUT from the local JSON file JSONFile. Reading it from the DB
    folder ReadKey is not implemented yet."""
    result = ComponentAccumulator()

    jsonFile = kwargs.get("JSONFile", "")
    if not jsonFile:
        raise ValueError("JSONFile (local file) must be set")
    import os
    if not os.path.isfile(jsonFile):
        raise RuntimeError(f"Cannot find the local file {jsonFile}")

    result.addCondAlgo(
        CompFactory.L1Muon.L1TGC.TgcWireLutCondAlg(name, **kwargs))
    return result


def TgcStripLutCondAlgCfg(
    flags,
    name="L1Muon.L1TGC.TgcStripLutCondAlg",
    **kwargs
):
    """Strip LUT from the local JSON file JSONFile. Reading it from the DB
    folder ReadKey is not implemented yet."""
    result = ComponentAccumulator()

    jsonFile = kwargs.get("JSONFile", "")
    if not jsonFile:
        raise ValueError("JSONFile (local file) must be set")
    import os
    if not os.path.isfile(jsonFile):
        raise RuntimeError(f"Cannot find the local file {jsonFile}")

    result.addCondAlgo(
        CompFactory.L1Muon.L1TGC.TgcStripLutCondAlg(name, **kwargs))
    return result


def TgcWCorrLutCondAlgCfg(
    flags,
    name="L1Muon.L1TGC.TgcWCorrLutCondAlg",
    **kwargs
):
    """WCorr LUT from the local JSON file JSONFile. Reading it from the DB
    folder ReadKey is not implemented yet."""
    result = ComponentAccumulator()

    jsonFile = kwargs.get("JSONFile", "")
    if not jsonFile:
        raise ValueError("JSONFile (local file) must be set")
    import os
    if not os.path.isfile(jsonFile):
        raise RuntimeError(f"Cannot find the local file {jsonFile}")

    result.addCondAlgo(
        CompFactory.L1Muon.L1TGC.TgcWCorrLutCondAlg(name, **kwargs))
    return result
