# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Framework import(s).
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator

# Local import(s).
from AthDeviceComps.DeviceConfigFlags import DeviceBackend


def HostCopyToolCfg(flags, **kwargs):
    '''Default "host side" copy object provider tool
    '''

    # Create an accumulator to hold the configuration.
    result = ComponentAccumulator()

    # Create the tool itself.
    tool = CompFactory.AthDevice.HostCopyTool(**kwargs)

    # Put monitoring on top of it, if requested.
    if flags.Device.Memory.Monitor:
        monitorTool = CompFactory.AthDevice.MonitoredCopyTool(
            'CopyMonitorTool', CopyTool=tool)
        tool = monitorTool
        pass

    # Add the "final" tool to the CA.
    result.setPrivateTools(tool)

    # Return the CA.
    return result


def HostMemoryResourceToolCfg(flags, **kwargs):
    '''Default "host side" memory resource provider tool
    '''

    # Create an accumulator to hold the configuration.
    result = ComponentAccumulator()

    # Make a decision based on the selected backend.
    if flags.Device.Backend in (DeviceBackend.CUDA, DeviceBackend.AlpakaNVIDIA):
        from AthCUDAServices.AthCUDAServicesConfig \
            import HostMemoryResourceToolCfg as CUDAHostMemoryResourceToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            CUDAHostMemoryResourceToolCfg(flags, **kwargs)))
    elif flags.Device.Backend in (DeviceBackend.HIPAMD,
                                  DeviceBackend.HIPNVIDIA,
                                  DeviceBackend.AlpakaAMD):
        from AthHIPComps.AthHIPCompsConfig \
            import HostMemoryResourceToolCfg as HIPHostMemoryResourceToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            HIPHostMemoryResourceToolCfg(flags, **kwargs)))
    else:
        # For CPU or fallback, use the generic host memory resource tool.
        result.setPrivateTools(
            CompFactory.AthDevice.HostMemoryResourceTool(**kwargs))
        pass

    # Return the CA.
    return result


def DeviceMemoryResourceToolCfg(flags, **kwargs):
    '''Default "device side" memory resource provider tool
    '''

    # Create an accumulator to hold the configuration.
    result = ComponentAccumulator()

    # Make a decision based on the selected backend.
    if flags.Device.Backend in (DeviceBackend.CUDA, DeviceBackend.AlpakaNVIDIA):
        from AthCUDAServices.AthCUDAServicesConfig \
            import DeviceMemoryResourceToolCfg as \
            CUDADeviceMemoryResourceToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            CUDADeviceMemoryResourceToolCfg(flags, **kwargs)))
    elif flags.Device.Backend in (DeviceBackend.HIPAMD,
                                  DeviceBackend.HIPNVIDIA,
                                  DeviceBackend.AlpakaAMD):
        from AthHIPComps.AthHIPCompsConfig \
            import DeviceMemoryResourceToolCfg as HIPDeviceMemoryResourceToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            HIPDeviceMemoryResourceToolCfg(flags, **kwargs)))
    elif flags.Device.Backend == DeviceBackend.AlpakaCPU:
        result.setPrivateTools(
            CompFactory.AthDevice.HostMemoryResourceTool(**kwargs))
    else:
        raise RuntimeError('No device memory resource tool is available for '
                           'the selected backend: {}'.format(
                               flags.Device.Backend))

    # Return the CA.
    return result


def SharedMemoryResourceToolCfg(flags, **kwargs):
    '''Default "host/device shared" memory resource provider tool
    '''

    # Create an accumulator to hold the configuration.
    result = ComponentAccumulator()

    # Make a decision based on the selected backend.
    if flags.Device.Backend in (DeviceBackend.CUDA, DeviceBackend.AlpakaNVIDIA):
        from AthCUDAServices.AthCUDAServicesConfig \
            import ManagedMemoryResourceToolCfg as \
            CUDAManagedMemoryResourceToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            CUDAManagedMemoryResourceToolCfg(flags, **kwargs)))
    elif flags.Device.Backend in (DeviceBackend.HIPAMD,
                                  DeviceBackend.HIPNVIDIA,
                                  DeviceBackend.AlpakaAMD):
        from AthHIPComps.AthHIPCompsConfig \
            import ManagedMemoryResourceToolCfg as \
            HIPManagedMemoryResourceToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            HIPManagedMemoryResourceToolCfg(flags, **kwargs)))
    elif flags.Device.Backend == DeviceBackend.AlpakaCPU:
        result.setPrivateTools(
            CompFactory.AthDevice.HostMemoryResourceTool(**kwargs))
    else:
        raise RuntimeError('No shared memory resource tool is available for '
                           'the selected backend: {}'.format(
                               flags.Device.Backend))

    # Return the CA.
    return result


def MemoryResourcesToolCfg(flags, **kwargs):
    '''Default tool providing the IMemoryResourcesTool interface for the
       selected backend
    '''

    # Create an accumulator to hold the configuration.
    result = ComponentAccumulator()

    # Make a decision based on the selected backend.
    if flags.Device.Backend in (DeviceBackend.CUDA, DeviceBackend.AlpakaNVIDIA):
        from AthCUDAServices.AthCUDAServicesConfig \
            import MemoryResourcesToolCfg as CUDAMemoryResourcesToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            CUDAMemoryResourcesToolCfg(flags, **kwargs)))
    elif flags.Device.Backend in (DeviceBackend.HIPAMD,
                                  DeviceBackend.HIPNVIDIA,
                                  DeviceBackend.AlpakaAMD):
        from AthHIPComps.AthHIPCompsConfig \
            import MemoryResourcesToolCfg as HIPMemoryResourcesToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            HIPMemoryResourcesToolCfg(flags, **kwargs)))
    elif flags.Device.Backend == DeviceBackend.AlpakaCPU:
        tool = CompFactory.AthDevice.MemoryResourcesAdaptorTool(**kwargs)
        tool.MainMRTool = result.popToolsAndMerge(HostMemoryResourceToolCfg(flags))
        tool.HostMRTool = result.popToolsAndMerge(HostMemoryResourceToolCfg(flags))
        result.setPrivateTools(tool)
    else:
        raise RuntimeError('No memory resources tool is available for the '
                           'selected backend: {}'.format(flags.Device.Backend))

    # Return the CA.
    return result


def CopyToolCfg(flags, **kwargs):
    '''Default tool providing the ICopyTool interface for the selected backend
    '''

    # Create an accumulator to hold the configuration.
    result = ComponentAccumulator()

    # Make a decision based on the selected backend.
    if flags.Device.Backend in (DeviceBackend.CUDA, DeviceBackend.AlpakaNVIDIA):
        from AthCUDAServices.AthCUDAServicesConfig \
            import CopyToolCfg as CUDACopyToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            CUDACopyToolCfg(flags, **kwargs)))
    elif flags.Device.Backend in (DeviceBackend.HIPAMD,
                                  DeviceBackend.HIPNVIDIA,
                                  DeviceBackend.AlpakaAMD):
        from AthHIPComps.AthHIPCompsConfig \
            import CopyToolCfg as HIPCopyToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            HIPCopyToolCfg(flags, **kwargs)))
    elif flags.Device.Backend == DeviceBackend.AlpakaCPU:
        result.setPrivateTools(result.popToolsAndMerge(
            HostCopyToolCfg(flags, **kwargs)))
    else:
        raise RuntimeError('No copy tool is available for the selected '
                           'backend: {}'.format(flags.Device.Backend))

    # Return the CA.
    return result


def CopiesToolCfg(flags, **kwargs):
    '''Default tool providing the ICopiesTool interface for the selected backend
    '''

    # Create an accumulator to hold the configuration.
    result = ComponentAccumulator()

    # Make a decision based on the selected backend.
    if flags.Device.Backend in (DeviceBackend.CUDA, DeviceBackend.AlpakaNVIDIA):
        from AthCUDAServices.AthCUDAServicesConfig \
            import CopiesToolCfg as CUDACopiesToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            CUDACopiesToolCfg(flags, **kwargs)))
    elif flags.Device.Backend in (DeviceBackend.HIPAMD,
                                  DeviceBackend.HIPNVIDIA,
                                  DeviceBackend.AlpakaAMD):
        from AthHIPComps.AthHIPCompsConfig \
            import CopiesToolCfg as HIPCopiesToolCfg
        result.setPrivateTools(result.popToolsAndMerge(
            HIPCopiesToolCfg(flags, **kwargs)))
    elif flags.Device.Backend == DeviceBackend.AlpakaCPU:
        tool = CompFactory.AthDevice.CopiesAdaptorTool(**kwargs)
        tool.HostCopyTool = result.popToolsAndMerge(
            HostCopyToolCfg(flags, **kwargs))
        tool.DeviceCopyTool = result.popToolsAndMerge(
            HostCopyToolCfg(flags, **kwargs))
        result.setPrivateTools(tool)
    else:
        raise RuntimeError('No copies tool is available for the selected '
                           'backend: {}'.format(flags.Device.Backend))

    # Return the CA.
    return result
