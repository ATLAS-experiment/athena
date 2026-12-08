# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Python side of the codecs round-trip test utilities

This module is the registry of the AthRemoteExecCodecs integration tests:
CodecsTopCfg accumulates one sequence per codec, and the generic client
runner picks a client configuration function from here by name (--client-cfg).
"""

from AthenaCommon.CFElements import seqAND
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthenaPoolCnvSvc.PoolReadConfig import PoolReadCfg
from AthRemoteExecCodecs.Codecs import ByteStream, RootTBuffer, EDMSerialise
from McEventSelector.McEventSelectorConfig import McEventSelectorCfg
from AthRemoteExecCore.RemoteExecCodecs import Codec, Direction
from AthRemoteExecCore.RemoteExecFragments import (
    REMOTE_EXEC_REQUEST_KEY,
    RemoteExecTop,
    RequestAlg,
)
from ByteStreamCnvSvc.ByteStreamConfig import ByteStreamReadCfg

TEST_INTS = "test_ints"

# Sub-detector groups the selection test keeps; all present in the RAW_RUN3 sample
SELECTION_GROUPS = ["PIXEL", "TILECAL", "MUON"]


class test_NamedIntsCodec(Codec):
    """Python helper for test_NamedIntsCodec"""

    encoding = "protobuf"
    tool_type = CompFactory.AthRemoteExec.test_NamedIntsCodec

    def __init__(self, values: list[str]):
        if not values:
            raise ValueError("test_NamedIntsCodec carries at least one named integer")
        super().__init__(TEST_INTS)
        self.values = list(values)

    def sgKeys(self, key: str) -> list[str]:
        return list(self.values)

    def directionProperties(self, direction: Direction) -> dict[str, list[str]]:
        if direction is Direction.WriteToSG:
            return {"OutputInts": list(self.values)}
        return {"InputInts": list(self.values)}

    def __repr__(self):
        return f"test_NamedIntsCodec({self.values!r})"


def test_RawEventDigestCfg(
    flags, name: str = "RemoteExecSeqByteStreamDigest"
) -> ComponentAccumulator:
    """Server side: digest the decoded RawEvent into two ints"""

    cfg = ComponentAccumulator()
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_RawEventDigestAlg(
            name,
            Cache="bs_in",
            Size="bsSize",
            Hash="bsHash",
        )
    )

    return cfg


def test_RootObjectModifyCfg(flags) -> ComponentAccumulator:
    """Server side: modify the decoded histogram for the return trip"""

    cfg = ComponentAccumulator()
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_RootObjectModifyAlg(
            "RemoteExecSeqRootObjectModify",
            Input="test_hist",
            Output="test_hist_back",
        )
    )

    return cfg


def CodecsTopCfg(flags) -> RemoteExecTop:
    """Top level configuration. Attach all sequences that this package serves.

    Add one remote.add(...) block per codec.
    """
    remote = RemoteExecTop()

    remote.add(
        "RemoteExecSeqByteStream",
        test_RawEventDigestCfg(flags),
        outputs=["bsCheck"],
        boundaries={
            "bs_in": ByteStream(),
            "bsCheck": test_NamedIntsCodec(["bsSize", "bsHash"]),
        },
    )

    remote.add(
        "RemoteExecSeqByteStreamSelection",
        test_RawEventDigestCfg(flags, name="RemoteExecSeqByteStreamSelectionDigest"),
        outputs=["bsCheck"],
        boundaries={
            "bs_in": ByteStream(KeepDetectors=SELECTION_GROUPS),
            "bsCheck": test_NamedIntsCodec(["bsSize", "bsHash"]),
        },
    )

    remote.add(
        "RemoteExecSeqxAODTracks",
        test_TrackParticleCopyCfg(flags),
        outputs=["xaod_out"],
        boundaries={
            "xaod_in": EDMSerialise(
                collections=[
                    "xAOD::TrackParticleContainer#InDetTrackParticles",
                    "xAOD::TrackParticleAuxContainer#InDetTrackParticlesAux.",
                ],
            ),
            "xaod_out": EDMSerialise(
                collections=[
                    "xAOD::TrackParticleContainer#InDetTrackParticlesCopy",
                    "xAOD::TrackParticleAuxContainer#InDetTrackParticlesCopyAux.",
                ],
            ),
        },
        types={"xaod_out": "HLT::HLTResultMT"},  # Needed to resolve 'xaod_out' type
    )

    remote.add(
        "RemoteExecSeqLArRawChannels",
        test_LArRawChannelsPassCfg(flags),
        outputs=["lar_out"],
        boundaries={
            "lar_in": EDMSerialise(
                collections=[
                    "LArRawChannelContainer_p4#LArRawChannels",
                ],
            ),
            "lar_out": EDMSerialise(
                collections=[
                    "LArRawChannelContainer_p4#LArRawChannels",
                ],
            ),
        },
        types={"lar_out": "HLT::HLTResultMT"},  # Needed to resolve 'lar_out' type
    )

    remote.add(
        "RemoteExecSeqRootObject",
        test_RootObjectModifyCfg(flags),
        outputs=["test_hist_back"],
        boundaries={
            "test_hist": RootTBuffer(),
            "test_hist_back": RootTBuffer(),
        },
    )

    return remote


def CodecsLoopCfg(flags, **kwargs) -> ComponentAccumulator:
    """Configure the entire remote (server) job serving every sequence of this package"""

    if flags.Concurrency.NumThreads < 1:
        raise ValueError("CodecsLoopCfg needs Concurrency.NumThreads >= 1")

    cfg = MainServicesCfg(flags)
    cfg.setAppProperty(
        "EventLoop",
        "AthRemoteExec::RemoteExecHiveEventLoopMgr/RemoteExecHiveEventLoopMgr",
        overwrite=True,
    )

    cfg.getEventAlgo("SGInputLoader").ExtraOutputs.add(
        (
            "AthRemoteExec::RequestDescriptor",
            f"StoreGateSvc+{REMOTE_EXEC_REQUEST_KEY}",
        )
    )

    remote = CodecsTopCfg(flags)
    cfg.merge(remote.build(flags))

    # The xAOD encoder serialises its containers dynamically (no declared
    # handles); declare the decorated copy as its input so the scheduler orders
    # it after the decorate algorithm, whose outputs are declared handles.
    cfg.getEventAlgo("RemoteExecSeqxAODTracksOutputCnvAlg").ExtraInputs = {
        ("xAOD::TrackParticleContainer", "StoreGateSvc+InDetTrackParticlesCopy"),
        ("xAOD::TrackParticleAuxContainer", "StoreGateSvc+InDetTrackParticlesCopyAux."),
    }

    # The LAr reply re-encodes the container the deserialiser wrote through the
    # raw store; declare the dependency so the scheduler orders it.
    cfg.getEventAlgo("RemoteExecSeqLArRawChannelsOutputCnvAlg").ExtraInputs = {
        ("LArRawChannelContainer", "StoreGateSvc+LArRawChannels"),
    }

    for key, value in remote.properties.items():
        kwargs.setdefault(key, value)
    kwargs.setdefault("SchedulerSvc", "AvalancheSchedulerSvc")
    cfg.addService(
        CompFactory.AthRemoteExec.RemoteExecHiveEventLoopMgr(
            "RemoteExecHiveEventLoopMgr", **kwargs
        )
    )

    # The server reads no bytestream input of its own, but the codec installs
    # the events it decodes into the provider.
    cfg.addService(CompFactory.ROBDataProviderSvc())

    return cfg


def ByteStreamClientCfg(flags, target, **kwargs) -> ComponentAccumulator:
    """Configure the bytestream round-trip client job"""

    cfg = MainServicesCfg(flags)
    cfg.merge(ByteStreamReadCfg(flags))

    # Take the remote server configuration, declare that it's viewed by the
    # client and ask for the remote sequence
    fragment = CodecsTopCfg(flags).onClient().fragment("RemoteExecSeqByteStream")
    cfg.addEventAlgo(
        RequestAlg("RemoteExecByteStreamRequest", fragment, target=target, **kwargs)
    )

    # Algorithm that compares the digests of the original and the returned event
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_RawEventVerifyAlg(
            "RemoteExecByteStreamVerify", Size="bsSize", Hash="bsHash"
        )
    )

    return cfg


def ByteStreamSelectionClientCfg(flags, target, **kwargs) -> ComponentAccumulator:
    """Configure the bytestream selection client job: only the ROBs of the kept
    sub-detector groups travel to the server"""

    cfg = MainServicesCfg(flags)
    cfg.merge(ByteStreamReadCfg(flags))

    # Take the remote server configuration, declare that it's viewed by the
    # client and ask for the remote sequence
    fragment = (
        CodecsTopCfg(flags).onClient().fragment("RemoteExecSeqByteStreamSelection")
    )
    cfg.addEventAlgo(
        RequestAlg(
            "RemoteExecByteStreamSelectionRequest", fragment, target=target, **kwargs
        )
    )

    # Algorithm that compares the digests of the filtered original and the returned event
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_RawEventVerifyAlg(
            "RemoteExecByteStreamSelectionVerify",
            Size="bsSize",
            Hash="bsHash",
            KeepDetectors=SELECTION_GROUPS,
        )
    )

    return cfg


def test_TrackParticleCopyCfg(flags) -> ComponentAccumulator:
    """Server side: deserialise the containers and make a decorated deep copy"""

    cfg = ComponentAccumulator()

    # The deserialiser writes the containers through the raw store, so the
    # scheduler sees no dependency between it and the decorate algorithm.
    # Give the scheduler real data dependencies: the deserialiser declares the
    # outputs it creates, the decorate algorithm declares them as inputs.
    cfg.addSequence(seqAND("RemoteExecxAODTracksServerSeq"))
    container_deps = {
        ("xAOD::TrackParticleContainer", "StoreGateSvc+InDetTrackParticles"),
        ("xAOD::TrackParticleAuxContainer", "StoreGateSvc+InDetTrackParticlesAux."),
    }
    cfg.addEventAlgo(
        CompFactory.TriggerEDMDeserialiserAlg(
            "RemoteExecxAODTracksDeserialiser",
            ResultKey="xaod_in",
            ExtraOutputs=container_deps,
        )
    )
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_TrackParticleDecorateAlg(
            "RemoteExecxAODTracksDecorate",
            Original="InDetTrackParticles",
            Copy="InDetTrackParticlesCopy",
            Decoration="TrackPtGeV",
            ExtraInputs=container_deps,
        )
    )

    return cfg


def xAODTracksClientCfg(flags, target, **kwargs) -> ComponentAccumulator:
    """Configure the xAOD tracks client job: send InDetTrackParticles and verify
    the decorated copy that comes back"""

    cfg = MainServicesCfg(flags)
    cfg.merge(PoolReadCfg(flags))

    # Take the remote server configuration, declare that it's viewed by the
    # client and ask for the remote sequence
    fragment = CodecsTopCfg(flags).onClient().fragment("RemoteExecSeqxAODTracks")

    # The scheduler cannot see the deserialiser's raw-store writes: sequence the
    # verification after it explicitly.
    cfg.addEventAlgo(
        RequestAlg(
            "RemoteExecxAODTracksRequest",
            fragment,
            target=target,
            # The serialiser tool retrieves the collections dynamically (no
            # declared handles), so give the scheduler the explicit dependency.
            ExtraInputs={
                ("xAOD::TrackParticleContainer", "StoreGateSvc+InDetTrackParticles"),
                ("xAOD::TrackParticleAuxContainer", "StoreGateSvc+InDetTrackParticlesAux."),
            },
            **kwargs,
        ),
    )
    cfg.addEventAlgo(
        CompFactory.TriggerEDMDeserialiserAlg(
            "RemoteExecxAODTracksDeserialiser",
            ResultKey="xaod_out",
            # The deserialiser writes the containers through the raw store; the
            # verify algorithm reads them with declared handles, so the outputs
            # must be declared for the scheduler to see the dependency.
            ExtraOutputs={
                ("xAOD::TrackParticleContainer", "StoreGateSvc+InDetTrackParticlesCopy"),
                ("xAOD::TrackParticleAuxContainer", "StoreGateSvc+InDetTrackParticlesCopyAux."),
            },
        ),
    )
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_TrackParticleVerifyAlg(
            "RemoteExecxAODTracksVerify",
            Original="InDetTrackParticles",
            Copy="InDetTrackParticlesCopy",
            Decoration="TrackPtGeV",
        ),
    )

    return cfg


def test_LArRawChannelsPassCfg(flags) -> ComponentAccumulator:
    """Server side: deserialise the containers; the reply re-encodes them as-is"""

    cfg = ComponentAccumulator()
    cfg.addEventAlgo(
        CompFactory.TriggerEDMDeserialiserAlg(
            "RemoteExecLArRawChannelsDeserialiser",
            ResultKey="lar_in",
            # The deserialiser writes the container through the raw store;
            # declare the output so the framework sees the keys the boundary
            # codec produces, and the reply re-encodes them.
            ExtraOutputs={
                ("LArRawChannelContainer", "StoreGateSvc+LArRawChannels"),
            },
        ),
    )

    return cfg


def RootObjectClientCfg(flags, target, **kwargs) -> ComponentAccumulator:
    """Configure the input-less root-tbuffer round-trip client job.

    McEventSelector generates the events; the histogram that travels is
    created in this very job.
    """

    cfg = MainServicesCfg(flags)
    cfg.merge(McEventSelectorCfg(flags))

    fragment = CodecsTopCfg(flags).onClient().fragment("RemoteExecSeqRootObject")
    cfg.addEventAlgo(
        RequestAlg("RemoteExecRootObjectRequest", fragment, target=target, **kwargs)
    )

    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_RootObjectCreateAlg(
            "RemoteExecRootObjectCreate", Output="test_hist"
        )
    )
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_RootObjectVerifyAlg(
            "RemoteExecRootObjectVerify", Input="test_hist_back"
        )
    )

    return cfg


def LArRawChannelsClientCfg(flags, target, **kwargs) -> ComponentAccumulator:
    """Configure the LArRawChannels client job: send the container read from the
    RDO input and verify the one that comes back"""

    cfg = MainServicesCfg(flags)
    cfg.merge(PoolReadCfg(flags))

    # Take the remote server configuration, declare that it's viewed by the
    # client and ask for the remote sequence
    fragment = CodecsTopCfg(flags).onClient().fragment("RemoteExecSeqLArRawChannels")

    cfg.addEventAlgo(
        RequestAlg(
            "RemoteExecLArRawChannelsRequest",
            fragment,
            target=target,
            # The serialiser tool retrieves the container dynamically (no
            # declared handles), so give the scheduler the explicit dependency.
            ExtraInputs={
                ("LArRawChannelContainer", "StoreGateSvc+LArRawChannels"),
            },
            **kwargs,
        ),
    )
    cfg.addEventAlgo(
        CompFactory.TriggerEDMDeserialiserAlg(
            "RemoteExecLArRawChannelsReturnedDeserialiser",
            ResultKey="lar_out",
            # Record under 'Returned_' so the container does not clash with the
            # one read from the input.
            Prefix="Returned_",
            # The deserialiser writes the container through the raw store; the
            # verify algorithm reads it with a declared handle, so the output
            # must be declared for the scheduler to see the dependency.
            ExtraOutputs={
                ("LArRawChannelContainer", "StoreGateSvc+Returned_LArRawChannels"),
            },
        ),
    )
    cfg.addEventAlgo(
        CompFactory.AthRemoteExec.test_LArRawChannelsVerifyAlg(
            "RemoteExecLArRawChannelsVerify",
            Original="LArRawChannels",
            Returned="Returned_LArRawChannels",
        ),
    )

    return cfg
