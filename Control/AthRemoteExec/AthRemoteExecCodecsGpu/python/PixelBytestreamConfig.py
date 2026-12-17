# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
"""Server side of a request that carries pixel bytestream and strip cells"""

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator


def PixelBytestreamStripCellsToDeviceCfg(
    flags,
    bytestreamKey: str,
    stripCellsKey: str,
    outputKey: str,
    pixelCellsKey: str = "RemoteExecPixelCellsDevice",
    name: str = "RemoteExecPixelBsStripCells",
) -> ComponentAccumulator:
    """Pixel bytestream decoded on the GPU, strip cells appended, then sorted.

    The client sends the pixel ROBs with the ByteStream codec under
    @c bytestreamKey (e.g. ``ByteStream(KeepDetectors=["PIXEL"])``) and the
    strip cells with the TracccCells codec under @c stripCellsKey. On the
    server the ByteStream codec hands the raw event to the ROB data provider,
    where the pixel decoder reads it into device memory under
    @c pixelCellsKey; ActsTrk::DeviceCellMergeAlg then merges them with the
    strip cells, decoded into host memory, and sorts everything into traccc's
    cell order on the device, under @c outputKey, for the device clusterization.
    """
    from ActsGPUDataPreparation.ActsGPUDataPreparationConfig import (
        DeviceCellMergeAlgCfg,
    )
    from ITkPixelByteStreamCnv.ITkPixelByteStreamCnvConfig import (
        ITkPixelDecodingTracccCellsCUDAAlgCfg,
    )

    acc = ComponentAccumulator()
    acc.merge(
        ITkPixelDecodingTracccCellsCUDAAlgCfg(
            flags,
            name=f"{name}PixelDecoder",
            TracccCells=pixelCellsKey,
            # Run only once the ByteStream codec has set the next event
            ExtraInputs=[
                ("AthRemoteExec::RawEventCache", f"StoreGateSvc+{bytestreamKey}")
            ],
        )
    )
    acc.merge(
        DeviceCellMergeAlgCfg(
            flags,
            name=f"{name}CellMerge",
            DeviceInputs=[pixelCellsKey],
            HostInputs=[stripCellsKey],
            Output=outputKey,
        )
    )
    return acc
