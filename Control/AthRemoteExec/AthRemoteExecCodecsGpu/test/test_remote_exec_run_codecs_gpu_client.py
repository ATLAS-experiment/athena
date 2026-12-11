#!/usr/bin/env python
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

import test_utils
from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.TestDefaults import defaultConditionsTags, defaultGeometryTags
from InDetConfig.ConfigurationHelpers import OnlyTrackingPreInclude

if __name__ == "__main__":
    import sys

    flags = initConfigFlags()
    flags.Exec.MaxEvents = 10
    flags.Concurrency.NumThreads = 2
    flags.Concurrency.NumConcurrentEvents = 2
    flags.Concurrency.NumOffloadThreads = 8

    flags.Tracking.doPixelDigitalClustering = True
    flags.Acts.TrackingGeometry.UseBlueprint = True
    flags.Acts.TrackingGeometry.BuildDetrayGeometry = True
    flags.GeoModel.AtlasVersion = defaultGeometryTags.RUN4
    flags.IOVDb.GlobalTag = defaultConditionsTags.RUN4_MC
    OnlyTrackingPreInclude(flags)
    flags.PerfMon.doFullMonMT = True

    parser = flags.getArgumentParser()
    parser.add_argument(
        "--target",
        required=True,
        help="host:port, or a file the server writes its port into",
    )
    parser.add_argument(
        "--client-cfg",
        default="TracccClientCfg",
        help="Name of the client configuration function in test_utils",
    )
    parser.add_argument(
        "--ready-timeout",
        type=float,
        default=120.0,
        help="Seconds to wait for the server to answer",
    )
    args = flags.fillFromArgs(parser=parser)
    flags.lock()

    cfg = getattr(test_utils, args.client_cfg)(
        flags, args.target, ReadyTimeout=args.ready_timeout
    )
    cfg.printConfig(withDetails=True, summariseProps=False)
    sys.exit(0 if cfg.run().isSuccess() else 1)
