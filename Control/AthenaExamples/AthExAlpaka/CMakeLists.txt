# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Set the name of the package.
atlas_subdir( AthExAlpaka )

# External dependencies.
find_package( AthAlpakaUtilities )
find_package( vecmem )

# Add a component library that has Alpaka code in it. The kernel is in
# VectorTransform.cxx, which is compiled for the selected Alpaka backend.
atlas_add_alpaka_component( AthExAlpaka
   src/*.cxx src/*.h
   src/components/AthExAlpaka_entries.cxx
   DEVICE_SOURCES src/VectorTransform.cxx
   LINK_LIBRARIES AthAlpakaInterfacesLib AthDeviceInterfacesLib
                  AthenaBaseComps GaudiKernel vecmem::core )

# Install extra files from the package.
atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )

# Test(s) in the package. With a GPU backend they are skipped on nodes that do
# not have a suitable device.
set( _deviceCheck )
set( _skipCode )
set( _extraArgs )
if( alpaka_ACC_GPU_CUDA_ENABLE )
   set( _deviceCheck PRE_EXEC_SCRIPT "nvidia-check.sh || exit 2" )
   set( _skipCode SKIP_RETURN_CODE 2 )
   set( _extraArgs "Device.Backend=DeviceBackend.AlpakaNVIDIA" )
elseif( alpaka_ACC_GPU_HIP_ENABLE )
   set( _deviceCheck PRE_EXEC_SCRIPT "amd-check.sh || exit 2" )
   set( _skipCode SKIP_RETURN_CODE 2 )
   set( _extraArgs "Device.Backend=DeviceBackend.AlpakaAMD" )
endif()

atlas_add_test( AthExAlpaka_UnitTest ${_deviceCheck}
   SCRIPT athena.py --threads=1 AthExAlpaka/AthExAlpakaConfig.py ${_extraArgs}
   POST_EXEC_SCRIPT noerror.sh
   PROPERTIES ${_skipCode} )

atlas_add_test( AthExAlpaka_MT ${_deviceCheck}
   SCRIPT athena.py --threads=4 AthExAlpaka/AthExAlpakaConfig.py ${_extraArgs}
   POST_EXEC_SCRIPT noerror.sh
   PROPERTIES TIMEOUT 300 ${_skipCode} )
