#!/usr/bin/env python

#  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Compare CPU and GPU decoding to Ph2 RDOs:
# RDO -> Encoder -> BS -> GPU Decoder -> Traccc cells -> Ph2 RDO
#                     \-> CPU decoder ---------------/ 

import sys
from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.TestDefaults import (
   defaultGeometryTags, defaultConditionsTags, defaultTestFiles)
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
from PixelReadoutGeometry.PixelReadoutGeometryConfig import ITkPixelReadoutManagerCfg
from ITkPixelByteStreamCnv.ITkPixelByteStreamCnvConfig import ITkPixelEncodingAlgCfg
from ByteStreamCnvSvc.ByteStreamConfig import ByteStreamToRawEventAlgCfg
from ITkPixelByteStreamCnv.ITkPixelByteStreamCnvConfig import ITkPixelDecodingPhaseIIRDOAlgCfg
from ITkPixelByteStreamCnv.ITkPixelByteStreamCnvConfig import PixelPhaseIIRDOVsPhaseIIRDOValidationAlgCfg
from ActsGPUEventCnv.ActsGPUEventCnvConfig import TracccCellsToPhaseIIRDOConverterAlgCfg
from InDetConfig.ConfigurationHelpers import OnlyTrackingPreInclude
from PerfMonComps.PerfMonCompsConfig import PerfMonMTSvcCfg
from ITkPixelByteStreamCnv.ITkPixelByteStreamCnvConfig import ITkPixelDecodingTracccCellsCUDAAlgCfg

if __name__=="__main__":
   from AthenaCommon.Constants import DEBUG
   output_level = DEBUG

   flags = initConfigFlags()
   flags.GeoModel.AtlasVersion = defaultGeometryTags.RUN4
   flags.IOVDb.GlobalTag = defaultConditionsTags.RUN4_MC
   flags.Input.Files = defaultTestFiles.RDO_RUN4

   # The Detray (GPU) detector geometry is required by TracccCellsToPhaseIIRDOConverterAlgCfg
   flags.Acts.TrackingGeometry.BuildDetrayGeometry = True
   OnlyTrackingPreInclude(flags)

   flags.PerfMon.doFullMonMT = True
   flags.Exec.MaxEvents = 1

   # in cells->RDO the cell activation is lost if digital clustering is on
   # so for all conversion testing, use analog clustering
   flags.Tracking.doPixelDigitalClustering = False

   flags.fillFromArgs()
   flags.lock()

   cfg = MainServicesCfg(flags)

   # Read RDOs
   cfg.merge(PoolReadCfg(flags))

   # Encode RDOs to BS
   cfg.merge(ITkPixelReadoutManagerCfg(flags, name="ITkPixelReadoutManager"))
   cfg.merge(ITkPixelEncodingAlgCfg(flags))

   # Feed the encoded BS to the ROBDataProvider
   cfg.merge(ByteStreamToRawEventAlgCfg(flags, RawContainers = ["ITkPixelRawCont"]))

   # Decode BS to Phase-II RDOs
   cfg.merge(ITkPixelDecodingPhaseIIRDOAlgCfg(flags, nRDOs = 1200000,
      pixelRDOKey = "cpu_decoded_rdos", FailOnDecodingError = True,
      OutputLevel = output_level
      ))

   # Decode BS with a GPU; two steps: BS->cells on GPU, cells->RDOs on CPU
   cfg.merge(ITkPixelDecodingTracccCellsCUDAAlgCfg(flags,
      OutputLevel = output_level))
   cfg.merge(TracccCellsToPhaseIIRDOConverterAlgCfg(flags,
      PixelRDOs = "gpu_decoded_rdos",
      OutputLevel = output_level
      ))

   # Check that decoded RDOs are the same as the original ones
   cfg.merge(PixelPhaseIIRDOVsPhaseIIRDOValidationAlgCfg(flags,
      ReferenceRDOs = 'cpu_decoded_rdos',
      MonitoredRDOs = 'gpu_decoded_rdos',
      OutputLevel = output_level
      ))

   # Performance monitoring
   cfg.merge(PerfMonMTSvcCfg(flags))

   status = cfg.run()
   sys.exit(0 if status.isSuccess() else 1)
