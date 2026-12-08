# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Configuration for moving InDet RDOs between their transient and persistent forms in the event store.

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory


def PixelRdoToPersistentCfg(flags, name="PixelRdoToPersistentAlg", **kwargs):
    """Pixel RDO container -> InDetRawDataContainer_p2."""
    cfg = ComponentAccumulator()

    kwargs.setdefault("Transient", "ITkPixelRDOs")
    kwargs.setdefault("Persistent", "ITkPixelRDOs_p")
    cfg.addEventAlgo(CompFactory.InDetRdoCnv.PixelRdoToPersistentAlg(name, **kwargs))

    return cfg


def PixelRdoFromPersistentCfg(flags, name="PixelRdoFromPersistentAlg", **kwargs):
    """InDetRawDataContainer_p2 -> pixel RDO container."""
    cfg = ComponentAccumulator()

    kwargs.setdefault("Persistent", "ITkPixelRDOs_p")
    kwargs.setdefault("Transient", "ITkPixelRDOs_rebuilt")
    cfg.addEventAlgo(CompFactory.InDetRdoCnv.PixelRdoFromPersistentAlg(name, **kwargs))

    return cfg


def StripRdoToPersistentCfg(flags, name="StripRdoToPersistentAlg", **kwargs):
    """Strip RDO container -> SCT_RawDataContainer_p4."""
    cfg = ComponentAccumulator()

    kwargs.setdefault("Transient", "ITkStripRDOs")
    kwargs.setdefault("Persistent", "ITkStripRDOs_p")
    cfg.addEventAlgo(CompFactory.InDetRdoCnv.StripRdoToPersistentAlg(name, **kwargs))

    return cfg


def StripRdoFromPersistentCfg(flags, name="StripRdoFromPersistentAlg", **kwargs):
    """SCT_RawDataContainer_p4 -> strip RDO container."""
    cfg = ComponentAccumulator()

    kwargs.setdefault("Persistent", "ITkStripRDOs_p")
    kwargs.setdefault("Transient", "ITkStripRDOs_rebuilt")
    cfg.addEventAlgo(CompFactory.InDetRdoCnv.StripRdoFromPersistentAlg(name, **kwargs))

    return cfg
