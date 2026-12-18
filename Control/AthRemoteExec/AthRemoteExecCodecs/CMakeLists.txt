# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

atlas_subdir( AthRemoteExecCodecs )

find_package( ROOT COMPONENTS Core Hist )
find_package( MPI COMPONENTS CXX )

atlas_add_library( AthRemoteExecCodecsLib
   src/Bytestream.cxx
   src/BytestreamCodec.cxx
   src/EDMSerialiserCodec.cxx
   src/RootTBuffer.cxx
   src/RootTBufferCodec.cxx
   PUBLIC_HEADERS AthRemoteExecCodecs
   LINK_LIBRARIES AthRemoteExecCoreLib ByteStreamData ByteStreamCnvSvcBaseLib TrigOutputHandlingLib
                  AthContainers AthContainersRoot AthLinks ${ROOT_LIBRARIES} 
                  GaudiKernel StoreGateLib )

atlas_add_component( AthRemoteExecCodecs
   src/components/*.cxx
   LINK_LIBRARIES AthRemoteExecCodecsLib
)

atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )

atlas_add_component( AthRemoteExecCodecsTest
   test/test_bytestream_utils.cxx
   test/test_edm_utils.cxx
   test/test_tbuffer_utils.cxx
   LINK_LIBRARIES AthRemoteExecCodecsLib AthenaBaseComps CxxUtils GaudiKernel
                  SGTools StoreGateLib ByteStreamCnvSvcBaseLib LArRawEvent xAODTracking ${ROOT_LIBRARIES} )

atlas_install_scripts(
   test/test_remote_exec_bytestream_roundtrip.sh
   test/test_remote_exec_bytestream_selection.sh
   test/test_remote_exec_lar_raw_channels.sh
   test/test_remote_exec_root_tbuffer_roundtrip.sh
   test/test_remote_exec_codecs_mpi.sh
   test/test_remote_exec_xaod_tracks.sh
   test/test_remote_exec_run_codecs_server.py
   test/test_remote_exec_run_codecs_client.py )

atlas_add_test( Bytestream
   SOURCES test/remote_exec_bytestream.cxx
   LINK_LIBRARIES AthRemoteExecCodecsLib CxxUtils
   POST_EXEC_SCRIPT noerror.sh )

atlas_add_test( RootTBuffer
   SOURCES test/remote_exec_tbuffer.cxx
   LINK_LIBRARIES AthRemoteExecCodecsLib CxxUtils
   POST_EXEC_SCRIPT noerror.sh )

atlas_add_test( gRPCBytestreamRoundtrip
   SCRIPT test_remote_exec_bytestream_roundtrip.sh
   POST_EXEC_SCRIPT noerror.sh
   PRIVATE_WORKING_DIRECTORY )

atlas_add_test( gRPCBytestreamSelection
   SCRIPT test_remote_exec_bytestream_selection.sh
   POST_EXEC_SCRIPT noerror.sh
   PRIVATE_WORKING_DIRECTORY )

atlas_add_test( gRPCLArRawChannels
   SCRIPT test_remote_exec_lar_raw_channels.sh
   POST_EXEC_SCRIPT noerror.sh
   PRIVATE_WORKING_DIRECTORY )

atlas_add_test( gRPCxAODTracks
   SCRIPT test_remote_exec_xaod_tracks.sh
   POST_EXEC_SCRIPT noerror.sh
   PRIVATE_WORKING_DIRECTORY )

atlas_add_test( gRPCRootTBufferRoundtrip
   SCRIPT test_remote_exec_root_tbuffer_roundtrip.sh
   POST_EXEC_SCRIPT noerror.sh
   PRIVATE_WORKING_DIRECTORY )

foreach( codec ByteStream ByteStreamSelection RootObject xAODTracks LArRawChannels )
   atlas_add_test( MPI${codec}
      SCRIPT test_remote_exec_codecs_mpi.sh ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} ${codec}
      POST_EXEC_SCRIPT noerror.sh
      PRIVATE_WORKING_DIRECTORY )
endforeach()
