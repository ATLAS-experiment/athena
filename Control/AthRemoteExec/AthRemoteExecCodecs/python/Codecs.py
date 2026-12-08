# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Configuration for Codec tools"""

import re

from AthenaConfiguration.ComponentFactory import CompFactory
from AthRemoteExecCore.RemoteExecCodecs import Codec, Direction, Source
from TrigEDMConfig.DataScoutingInfo import TruncationThresholds


class ByteStream(Codec):
    """Codec for sending over complete RawEvent.

    An example of using this codec:
    ```python
    remote.add(
        ...
        boundaries={
            "bytestream": ByteStream(),
            ...
        },
        ...
    )
    ```
    or if only a subset of detectors is needed:
    ```python
    remote.add(
        ...
        boundaries={
            "bytestream": ByteStream(KeepDetectors=["PIXEL", "SCT"]),
            ...
        },
        ...
    )
    ```
    """

    encoding = "bytestream"
    tool_type = CompFactory.AthRemoteExec.BytestreamCodec
    schema_source = Source.none


class EDMSerialise(Codec):
    """Codec for sending over EDM containers with TriggerEDMSerialiserTool

    Each codec instance gets its own private TriggerEDMSerialiserTool, created
    by the codec's Serialiser ToolHandle and configured with the collections to
    serialise:

    ```python
    remote.add(
        ...
        boundaries={
            "xAOD_tracks": EDMSerialise(
                collections=[
                    "xAOD::TrackParticleContainer#InDetTrackParticles",
                    "xAOD::TrackParticleAuxContainer#InDetTrackParticlesAux.",
                ],
            ),
            ...
        },
        ...
    )
    ```

    On the receiving side the codec records HLT::HLTResultMT under the boundary
    key (i.e. "xAOD_tracks"); a TriggerEDMDeserialiserAlg with ResultKey set to
    the same key, then deserialises the containers back into StoreGate. Don't
    forget about declaring ExtraOutputs for deserialiser algorithm and
    ExtraInputs for algorithms that consume xAOD objects:
    ```python
    cfg.addEventAlgo(
        CompFactory.TriggerEDMDeserialiserAlg(
            "...",
            ResultKey="xAOD_tracks",
            ExtraOutputs={
                ("xAOD::TrackParticleContainer", "StoreGateSvc+InDetTrackParticles"),
                ("xAOD::TrackParticleAuxContainer", "StoreGateSvc+InDetTrackParticlesAux."),
            },
        )
    )

    cfg.addEventAlgo(
        CompFactory.MyAlgorithm(
            "...",
            ExtraInputs={
                ("xAOD::TrackParticleContainer", "StoreGateSvc+InDetTrackParticles"),
                ("xAOD::TrackParticleAuxContainer", "StoreGateSvc+InDetTrackParticlesAux."),
            },
        )
    )
    ```
    """

    def __init__(self, collections: list[str], **properties) -> None:
        """Construct Codec.

        :param collections: the TriggerEDMSerialiserTool CollectionsToSerialize
        entries (but without moduleId, which is explicitly set to 0), i.e.
        'TYPE#SG.key[Aux.]'.
        """

        super().__init__(**properties)
        self.collections = [f"{c};0" for c in collections]
        # For TP collections
        self.tpMap: dict[str, str] = {}
        for spec in self.collections:
            type_name = spec.split("#", 1)[0]
            match = re.fullmatch(r"(?P<transient>.+)_p\d+", type_name)
            if match:
                self.tpMap[match["transient"]] = type_name

    def sgKeys(self, key: str) -> list[str]:
        return [spec.split("#", 1)[1].split(";", 1)[0] for spec in self.collections]

    def tool(self, name: str, key: str, direction: Direction, sg_type: str = ""):
        tool = super().tool(name, key, direction, sg_type)

        tool.Serialiser = f"TriggerEDMSerialiserTool/{name}Serialiser"
        tool.Serialiser.CollectionsToSerialize = self.collections
        tool.Serialiser.TruncationThresholds = TruncationThresholds
        tool.Serialiser.TPTool.TPMap = self.tpMap
        # Disable these to remove warnings coming from missing proxy for HLTNav_Summary
        tool.Serialiser.DebugInfoWHKey = ""
        tool.Serialiser.NavigationSummaryRHKey = ""

        return tool

    encoding = "edm-serialiser"
    tool_type = CompFactory.AthRemoteExec.EDMSerialiserCodec
    schema_source = Source.derived


class RootTBuffer(Codec):
    """Codec for sending over any type with a ROOT dictionary.

    An example of using this codec:
    ```python
    remote.add(
        ...
        boundaries={
            "root_object": RootTBuffer(),
            ...
        },
        ...
    )
    ```
    """

    encoding = "root-tbuffer"
    tool_type = CompFactory.AthRemoteExec.RootTBufferCodec
    schema_source = Source.derived
