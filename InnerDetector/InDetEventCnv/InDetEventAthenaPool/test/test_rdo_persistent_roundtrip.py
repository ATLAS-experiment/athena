#!/usr/bin/env athena
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Read an ITk RDO file, convert the pixel and strip RDO containers to the
# persistent classes that can be streamed, convert them back, and fail if a
# single raw data word was moved.


def RdoPersistentRoundTripCfg(flags):
    """Convert to the persistent form and back again. Check if everything is unchanged."""
    from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
    from AthenaConfiguration.ComponentFactory import CompFactory
    from InDetEventAthenaPool.InDetRdoPersistentConfig import (
        PixelRdoFromPersistentCfg,
        PixelRdoToPersistentCfg,
        StripRdoFromPersistentCfg,
        StripRdoToPersistentCfg,
    )

    cfg = ComponentAccumulator()

    cfg.merge(PixelRdoToPersistentCfg(flags))
    cfg.merge(PixelRdoFromPersistentCfg(flags))
    cfg.addEventAlgo(
        CompFactory.InDetRdoCnv.PixelRdoCompareAlg(
            "PixelRdoCompareAlg", Left="ITkPixelRDOs", Right="ITkPixelRDOs_rebuilt"
        )
    )

    cfg.merge(StripRdoToPersistentCfg(flags))
    cfg.merge(StripRdoFromPersistentCfg(flags))
    cfg.addEventAlgo(
        CompFactory.InDetRdoCnv.StripRdoCompareAlg(
            "StripRdoCompareAlg", Left="ITkStripRDOs", Right="ITkStripRDOs_rebuilt"
        )
    )

    return cfg


if __name__ == "__main__":
    import sys

    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    from AthenaConfiguration.TestDefaults import defaultTestFiles

    flags = initConfigFlags()
    flags.Input.Files = defaultTestFiles.RDO_RUN4
    flags.Exec.MaxEvents = 2
    flags.fillFromArgs()
    flags.lock()

    from AthenaConfiguration.MainServicesConfig import MainServicesCfg
    acc = MainServicesCfg(flags)

    from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
    acc.merge(PoolReadCfg(flags))

    from PixelGeoModelXml.ITkPixelGeoModelConfig import ITkPixelReadoutGeometryCfg
    from StripGeoModelXml.ITkStripGeoModelConfig import ITkStripReadoutGeometryCfg
    acc.merge(ITkPixelReadoutGeometryCfg(flags))
    acc.merge(ITkStripReadoutGeometryCfg(flags))
    acc.merge(RdoPersistentRoundTripCfg(flags))

    status = acc.run()
    sys.exit(0 if status.isSuccess() else 1)
