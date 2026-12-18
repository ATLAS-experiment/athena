# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

atlas_subdir( AthRemoteExecCodecsGpu )

find_package(vecmem)
find_package(traccc)

atlas_add_library( AthRemoteExecCodecsGpuLib
   src/TracccEdmCodec.cxx
   src/TracccTrkParamCodec.cxx
   PUBLIC_HEADERS AthRemoteExecCodecsGpu
   LINK_LIBRARIES AthRemoteExecCoreLib
                  ActsGPUEventLib AthDeviceInterfacesLib
                  GaudiKernel StoreGateLib )

atlas_add_component( AthRemoteExecCodecsGpu
   src/components/*.cxx
   LINK_LIBRARIES AthRemoteExecCodecsGpuLib
)

atlas_add_component( AthRemoteExecCodecsGpuTest
   test/test_traccc_utils.cxx
   LINK_LIBRARIES ActsGPUEventLib AthenaBaseComps GaudiKernel InDetRawData
                  traccc::core vecmem::core )

atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )

atlas_install_scripts(
   test/test_remote_exec_traccc.sh
   test/test_remote_exec_run_codecs_gpu_server.py
   test/test_remote_exec_run_codecs_gpu_client.py )

atlas_add_test( TracccEdm
   SOURCES test/remote_exec_traccc_edm.cxx
   LINK_LIBRARIES traccc::core vecmem::core ActsGPUEventLib AthRemoteExecCodecsGpuLib
   POST_EXEC_SCRIPT noerror.sh )

atlas_add_test( TracccTrkParam
   SOURCES test/remote_exec_traccc_trkparam.cxx
   LINK_LIBRARIES ActsGPUEventLib AthRemoteExecCodecsGpuLib
   POST_EXEC_SCRIPT noerror.sh )

atlas_add_test( TracccCodecs
   PRE_EXEC_SCRIPT "nvidia-check.sh || exit 2"
   SCRIPT test_remote_exec_traccc.sh
   POST_EXEC_SCRIPT noerror.sh
   PRIVATE_WORKING_DIRECTORY
   PROPERTIES SKIP_RETURN_CODE 2 )
