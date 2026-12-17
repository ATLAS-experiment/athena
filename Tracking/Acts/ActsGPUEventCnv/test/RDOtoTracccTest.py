#!/usr/bin/env athena.py
#
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaCommon.Constants import DEBUG, INFO
from ActsConfig.ActsPhaseIIRawDataEdmConfig import (
    PhaseIIPixelRawDataContainerCfg,
    PhaseIIStripRawDataContainerCfg,
    )
from ActsGPUGeometry.ActsGPUGeometryConfig import DeviceDetectorDescriptionCondAlgCfg
from ActsGPUEventCnv.ActsGPUEventCnvConfig import (
    RDOtoTracccCellConverterAlgCfg,
    PhaseIIRDOtoTracccCellConverterAlgCfg,
    TracccCellValidationAlgCfg,
)

ComponentAccumulator.debugMode = "trackCA trackEventAlgo"

# Enable for development and testing:
# - DEBUG algs
# - config and SG dumps
TESTING = False
# Enable for performance testing:
# - runs input algo twice to make sure data from files are loaded in memory on
#   second execution
# - different input events (400 x ttbar, pu200)
PERFORMANCE_TESTING = False

def RDOtoTracccCellConversionTest(flags, cpu_cell_sorting: bool) -> ComponentAccumulator:
    acc = ComponentAccumulator()

    acc.merge(DeviceDetectorDescriptionCondAlgCfg(flags))

    Ph1Cells = "TracccCellsPh1"
    Ph2Cells = "TracccCellsPh2"

    output_level = DEBUG if TESTING else INFO

    if PERFORMANCE_TESTING:
        # Make sure the data are loaded in memory when the real algo starts
        acc.merge(RDOtoTracccCellConverterAlgCfg(flags,
            name="DummyPh1AlgToPreloadData",
            TracccCells = "DummyCells1",
            CPUCellSorting = False,
            ))
    acc.merge(RDOtoTracccCellConverterAlgCfg(flags,
        TracccCells = Ph1Cells,
        CPUCellSorting = cpu_cell_sorting,
        OutputLevel = output_level,
        ))

    # Make the PhaseII RDO containers available
    acc.merge(PhaseIIPixelRawDataContainerCfg(flags))
    acc.merge(PhaseIIStripRawDataContainerCfg(flags))
    if PERFORMANCE_TESTING:
        # Make sure the data are loaded in memory when the real algo starts
        acc.merge(PhaseIIRDOtoTracccCellConverterAlgCfg(flags,
            name="DummyPh2AlgToPreloadData",
            TracccCells = "DummyCells2",
            CPUCellSorting = False,
            ))
    acc.merge(PhaseIIRDOtoTracccCellConverterAlgCfg(flags,
        TracccCells = Ph2Cells,
        CPUCellSorting = cpu_cell_sorting,
        OutputLevel = output_level,
        ))

    acc.merge(TracccCellValidationAlgCfg(flags,
        name = "ValidatePh2Cells",
        ReferenceCells = Ph1Cells,
        Cells = Ph2Cells,
    ))

    return acc


if __name__ == "__main__":
    from AthenaConfiguration.AllConfigFlags import initConfigFlags
    from AthenaConfiguration.TestDefaults import defaultTestFiles
    flags = initConfigFlags()

    # Conversion tests use analog clustering: with digital clustering the
    # cell activation is 1 and the ToT is lost
    flags.Tracking.doPixelDigitalClustering = False
    # the build of detray geometry is required for the GPU chains
    flags.Acts.TrackingGeometry.BuildDetrayGeometry = True

    # Keep calo/muon out of the tracking geometry: the calo volumes cannot be
    # converted to a consistent Detray geometry
    from InDetConfig.ConfigurationHelpers import OnlyTrackingPreInclude
    OnlyTrackingPreInclude(flags)

    flags.Input.Files = defaultTestFiles.RDO_RUN4

    if TESTING:
        flags.Scheduler.ShowDataDeps          = True
        flags.Scheduler.ShowDataFlow          = True
        flags.Scheduler.CheckDependencies     = True

    flags.PerfMon.doFullMonMT = True
    if not PERFORMANCE_TESTING:
        flags.Exec.MaxEvents = 1

    flags.fillFromArgs()

    flags.lock()
    if TESTING:
        flags.dump()

    from AthenaConfiguration.MainServicesConfig import MainServicesCfg
    acc = MainServicesCfg(flags)
    from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
    acc.merge(PoolReadCfg(flags))

    msg_svc = acc.getService('MessageSvc')
    msg_svc.Format = "%t % F%{:d}W%C%7W%R%T %0W%M".format(flags.Common.MsgSourceLength)

    # Needed for PixelID and SCT_ID
    from PixelGeoModelXml.ITkPixelGeoModelConfig import ITkPixelReadoutGeometryCfg
    acc.merge(ITkPixelReadoutGeometryCfg(flags))
    from StripGeoModelXml.ITkStripGeoModelConfig import ITkStripReadoutGeometryCfg
    acc.merge(ITkStripReadoutGeometryCfg(flags))

    acc.merge(RDOtoTracccCellConversionTest(
        flags,
        cpu_cell_sorting=False
        ))
    acc.printConfig(withDetails=True, summariseProps=True)

    if PERFORMANCE_TESTING:
        from PerfMonComps.PerfMonCompsConfig import PerfMonMTSvcCfg
        acc.merge(PerfMonMTSvcCfg(flags))

    if TESTING:
        sg = acc.getService("StoreGateSvc")
        sg.Dump = True

    statusCode = acc.run(flags.Exec.MaxEvents)
    assert statusCode.isSuccess(), "Application execution did not succeed"
