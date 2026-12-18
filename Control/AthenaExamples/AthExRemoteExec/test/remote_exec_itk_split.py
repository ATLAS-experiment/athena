#!/usr/bin/env python
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""ITk ACTS GPU tracking split between a client and a GPU server.

  remote_exec_itk_split.py --role=server --pipeline=g180 --port-file=port.txt &
  remote_exec_itk_split.py --role=client --pipeline=g180 --target=port.txt \\
      --filesInput=<RDO>

The client sends the pixel bytestream and the strip cells; the server runs the
GPU part of the pipeline and the client finishes it up to the TrackParticles.
--role=mono runs the same pipeline in one job, from the RDOs, as a reference.
"""

import sys

from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.TestDefaults import (
    defaultConditionsTags,
    defaultGeometryTags,
    defaultTestFiles,
)
from AthExRemoteExec.RemoteExecItkSplit import (
    ItkSplitActiveFlags,
    ItkSplitClientCfg,
    ItkSplitFlags,
    ItkSplitMonoCfg,
    ItkSplitServerCfg,
    Pipeline,
)


def main():
    flags = initConfigFlags()
    flags.GeoModel.AtlasVersion = defaultGeometryTags.RUN4
    flags.IOVDb.GlobalTag = defaultConditionsTags.RUN4_MC
    flags.Concurrency.NumThreads = 2
    flags.Concurrency.NumConcurrentEvents = 2

    parser = flags.getArgumentParser()
    parser.add_argument("--role", choices=("server", "client", "mono"), required=True)
    parser.add_argument(
        "--pipeline",
        choices=[p.value for p in Pipeline],
        default=Pipeline.G180.value,
        help="Which part of the tracking runs on the GPU",
    )
    parser.add_argument(
        "--port", type=int, default=0, help="server: TCP port to bind; 0 lets the OS choose"
    )
    parser.add_argument(
        "--port-file", default="", help="server: file to write the bound port to"
    )
    parser.add_argument(
        "--queue-limit",
        type=int,
        default=128,
        help="server: queued requests before clients are refused",
    )
    parser.add_argument(
        "--target", default="", help="client: host:port, or the server's port file"
    )
    parser.add_argument(
        "--ready-timeout",
        type=float,
        default=300.0,
        help="client: seconds to wait for the server to answer",
    )

    # Defaults the command line may override
    args, _ = parser.parse_known_args()
    if args.role == "server":
        flags.Input.Files = []
        flags.Exec.MaxEvents = -1  # serve until stopped, or --evtMax requests
        flags.GeoModel.Align.Dynamic = False
    else:
        flags.Input.Files = defaultTestFiles.RDO_RUN4
        # The RequestAlg waits for the server on a fiber
        flags.Concurrency.NumOffloadThreads = 8

    pipeline = Pipeline(args.pipeline)
    ItkSplitFlags(flags, pipeline)
    args = flags.fillFromArgs(parser=parser)
    flags = ItkSplitActiveFlags(flags)
    flags.lock()

    if args.role == "server":
        cfg = ItkSplitServerCfg(
            flags,
            pipeline,
            Port=args.port,
            PortFile=args.port_file,
            QueueLimit=args.queue_limit,
        )
    elif args.role == "client":
        if not args.target:
            parser.error("--role=client needs --target")
        cfg = ItkSplitClientCfg(
            flags, pipeline, args.target, ReadyTimeout=args.ready_timeout
        )
    else:
        cfg = ItkSplitMonoCfg(flags, pipeline)

    cfg.printConfig(withDetails=True, summariseProps=False)
    # With --config-only, run() only stores the configuration
    return 0 if cfg.run().isSuccess() else 1


if __name__ == "__main__":
    sys.exit(main())
