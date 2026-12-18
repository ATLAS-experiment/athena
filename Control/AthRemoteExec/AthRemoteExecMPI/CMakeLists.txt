# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

atlas_subdir( AthRemoteExecMPI )

find_package( bmpi3 )
find_package( Boost COMPONENTS serialization )


atlas_add_library( AthRemoteExecMPILib
   src/MPIServer.cxx src/MPIClient.cxx src/MPICommon.cxx
   PUBLIC_HEADERS AthRemoteExecMPI
   LINK_LIBRARIES AthRemoteExecWireLib
   PRIVATE_LINK_LIBRARIES ${Boost_LIBRARIES} bmpi3::bmpi3 )

atlas_add_executable( athremoteexec_mpi_wake
   src/MPIWake.cxx
   LINK_LIBRARIES AthRemoteExecWireLib AthRemoteExecMPILib ${Boost_LIBRARIES} bmpi3::bmpi3 )

atlas_add_test( MPIRoundTrip
   SOURCES test/mpi_roundtrip.cxx
   INCLUDE_DIRS ${Boost_INCLUDE_DIRS}
   LINK_LIBRARIES AthRemoteExecMPILib AthRemoteExecWireLib ${Boost_LIBRARIES} bmpi3::bmpi3 TestTools
   NOEXEC )

atlas_add_test( MPIRoundTripRun
   SCRIPT ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} 2
          ${CMAKE_CURRENT_BINARY_DIR}/test-bin/MPIRoundTrip.exe
   POST_EXEC_SCRIPT noerror.sh 
   PROPERTIES PROCESSORS 2 )
