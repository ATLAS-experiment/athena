#!/usr/bin/env python

#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.TestDefaults import (
  defaultTestFiles,
  defaultGeometryTags,
  defaultConditionsTags)
from InDetConfig.ConfigurationHelpers import OnlyTrackingPreInclude
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
from PixelReadoutGeometry.PixelReadoutGeometryConfig import ITkPixelReadoutManagerCfg
from ITkPixelByteStreamCnv.ITkPixelByteStreamCnvConfig import (
  ITkPixelDecodingTracccCellAlgCfg,
  ITkPixelEncodingAlgCfg)
from ByteStreamCnvSvc.ByteStreamConfig import ByteStreamToRawEventAlgCfg
from ActsGPUGeometry.ActsGPUGeometryConfig import DeviceDetectorDescriptionCondAlgCfg
from ActsGPUEventCnv.ActsGPUEventCnvConfig import (
  RDOtoTracccCellConverterAlgCfg,
  TracccCellValidationAlgCfg)
from PerfMonComps.PerfMonCompsConfig import PerfMonMTSvcCfg
import sys

if __name__=="__main__":
  from AthenaCommon.Constants import INFO
  output_level = INFO

  flags = initConfigFlags()

  flags.Input.Files = defaultTestFiles.RDO_RUN4
  flags.GeoModel.AtlasVersion = defaultGeometryTags.RUN4
  flags.IOVDb.GlobalTag = defaultConditionsTags.RUN4_MC

  # Detector description service configuration: make detray geometry
  flags.Acts.TrackingGeometry.UseBlueprint = True
  flags.Acts.TrackingGeometry.BuildDetrayGeometry = True
  # Keep calo/muon out of the tracking geometry: the calo volumes cannot be
  # converted to a consistent Detray geometry
  OnlyTrackingPreInclude(flags)

  flags.PerfMon.doFullMonMT = True
  flags.Exec.MaxEvents = 1
  # Conversion tests use analog clustering: 
  # during BS->cells, the cell activation is lost otheriwse
  flags.Tracking.doPixelDigitalClustering = False

  flags.fillFromArgs()
  flags.lock()

  cfg = MainServicesCfg(flags)
  msg_svc = cfg.getService('MessageSvc')
  msg_svc.Format = "%t % F%{:d}W%C%7W%R%T %0W%M".format(flags.Common.MsgSourceLength)

  # Read RDOs
  cfg.merge(PoolReadCfg(flags))

  # ---- Make cells from BS: this is what we're testing. RDO -> BS -> cells
  # Encode RDOs to BS
  cfg.merge(ITkPixelReadoutManagerCfg(flags, name="ITkPixelReadoutManager"))
  cfg.merge(ITkPixelEncodingAlgCfg(flags))
  # Feed the encoded BS to the ROBDataProvider
  cfg.merge(ByteStreamToRawEventAlgCfg(flags, RawContainers = ["ITkPixelRawCont"]))
  # For geometry ID mapping
  cfg.merge(DeviceDetectorDescriptionCondAlgCfg(flags))
  # BS -> Traccc cells
  cfg.merge(ITkPixelDecodingTracccCellAlgCfg(flags, TracccCells = "monitored",
    OutputLevel = output_level))

  # ---- Use RDO to Cells algorithm as a reference. RDO -> Cells
  # Sort on CPU. ITkDecodingTracccCellAlgCfg "naturally" makes cell grouped
  # by module since the input data is also grouped by module.
  cfg.merge(RDOtoTracccCellConverterAlgCfg(flags, TracccCells = "reference",
    CPUCellSorting = True,
    ConvertPixelRDOs = True, ConvertStripRDOs = False,
    OutputLevel = output_level))

  # ---- Check that cells made from byte stream and those made from RDOs match
  cfg.merge(TracccCellValidationAlgCfg(flags,
    ReferenceCells = "reference", Cells = "monitored",
    SortBeforeCompare = True, OutputLevel = output_level))

  cfg.merge(PerfMonMTSvcCfg(flags))

  status = cfg.run()
  sys.exit(0 if status.isSuccess() else 1)
