# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Configuration for GPU Codec tools"""

from AthenaConfiguration.ComponentFactory import CompFactory
from AthRemoteExecCore.RemoteExecCodecs import Codec, Direction, Source


class _TracccEdmBase(Codec):
    """This is a base class for all codecs involving traccc EDM.

    It helps with setting up tools that the codec requires:
    - AthDevice::IMemoryResourceTool -> Host memory resource
    - AthDevice::ICopyTool -> vecmem::copy tool provider
    """

    schema_source = Source.none

    def __init__(
        self,
        encodeHostMR=None,
        encodeCopyTool=None,
        decodeHostMR=None,
        decodeCopyTool=None,
        **properties,
    ):
        """Set up the tools:
        - encodeHostMR and encodeCopyTool -> tools for the encoding instance
        - decodeHostMR and decodeCopyTool -> tools for the decoding instance
        """

        super().__init__(**properties)

        self._encode_tools = {}
        if encodeHostMR is not None:
            self._encode_tools["HostMR"] = encodeHostMR
        if encodeCopyTool is not None:
            self._encode_tools["CopyProviderTool"] = encodeCopyTool

        self._decode_tools = {}
        if decodeHostMR is not None:
            self._decode_tools["HostMR"] = decodeHostMR
        if decodeCopyTool is not None:
            self._decode_tools["CopyProviderTool"] = decodeCopyTool

    def directionProperties(self, direction):
        if direction is Direction.ReadFromSG:
            return dict(self._encode_tools)
        return dict(self._decode_tools)


class TracccMeasurements(_TracccEdmBase):
    """Codec for sending traccc::edm::measurement_collection

    An example of using this codec:
    ```python
    remote.add(
        ...
        boundaries={
            "TracccMeasurementCollection": TracccMeasurements(),
            ...
        },
        ...
    )
    ```
    """

    encoding = "traccc-edm/measurements"
    tool_type = CompFactory.AthRemoteExec.TracccMeasurementCodec


class TracccSpacepoints(_TracccEdmBase):
    """Codec for sending traccc::edm::spacepoint_collection

    An example of using this codec:
    ```python
    remote.add(
        ...
        boundaries={
            "TracccPixelSpacepointCollection": TracccSpacepoints(),
            ...
        },
        ...
    )
    ```
    """

    encoding = "traccc-edm/spacepoints"
    tool_type = CompFactory.AthRemoteExec.TracccSpacepointCodec


class TracccSeeds(_TracccEdmBase):
    """Codec for sending traccc::edm::seed_collection

    An example of using this codec:
    ```python
    remote.add(
        ...
        boundaries={
            "TracccPixelSeedCollection": TracccSeeds(),
            ...
        },
        ...
    )
    ```
    """

    encoding = "traccc-edm/seeds"
    tool_type = CompFactory.AthRemoteExec.TracccSeedCollectionCodec


class TracccCells(_TracccEdmBase):
    """Codec for sending traccc::edm::silicon_cell_collection

    An example of using this codec:
    ```python
    remote.add(
        ...
        boundaries={
            "TracccCellCollection": TracccCells(),
            ...
        },
        ...
    )
    ```
    """

    encoding = "traccc-edm/cells"
    tool_type = CompFactory.AthRemoteExec.TracccCellCodec


class TracccClusters(_TracccEdmBase):
    """Codec for sending traccc::edm::silicon_cluster_collection

    An example of using this codec:
    ```python
    remote.add(
        ...
        boundaries={
            "TracccClusterCollection": TracccClusters(),
            ...
        },
        ...
    )
    ```
    """

    encoding = "traccc-edm/clusters"
    tool_type = CompFactory.AthRemoteExec.TracccClusterCodec


class TracccTracks(_TracccEdmBase):
    """Codec for sending traccc::edm::track_container

    An example of using this codec:
    ```python
    remote.add(
        ...
        boundaries={
            "TracccTrackCollection": TracccTracks(),
            ...
        },
        ...
    )
    ```
    """

    encoding = "traccc-edm/tracks"
    tool_type = CompFactory.AthRemoteExec.TracccTrackContainerCodec


class TracccTrackParameters(_TracccEdmBase):
    """Codec for sending traccc::bound_track_parameters_collection_types::buffer

    An example of using this codec:
    ```python
    remote.add(
        ...
        boundaries={
            "TracccTrackParameterCollection": TracccTrackParameters(),
            ...
        },
        ...
    )
    ```
    """

    encoding = "traccc-edm/track-parameters"
    tool_type = CompFactory.AthRemoteExec.TracccTrackParametersCodec


class TracccTrkParams(Codec):
    """Codec for sending ActsTrk::TracccTrkParamHostCollection

    The packed seed track parameters and seed measurement indices that
    TracccTrkParamDeviceConverterAlg leaves in host memory (the g180 pipeline),
    for TracccTrkParamConverterAlg on the other side. Host memory at both ends,
    so it needs no tools. The measurement indices point into the traccc
    measurements, which have to cross as well:
    ```python
    remote.add(
        ...
        boundaries={
            "TracccMeasurementCollection": TracccMeasurements(),
            "TracccPixelSeedsPackedTrkParams": TracccTrkParams(),
            ...
        },
        ...
    )
    ```
    """

    encoding = "traccc-edm/packed-trk-params"
    tool_type = CompFactory.AthRemoteExec.TracccTrkParamCodec
    schema_source = Source.none
