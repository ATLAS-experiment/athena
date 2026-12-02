# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name
atlas_subdir( TrigByteStreamCnvSvc )

# External dependencies
find_package( tdaq-common COMPONENTS eformat eformat_write )
find_package( Boost )

# Components in the package
atlas_add_component(
  TrigByteStreamCnvSvc
    src/*.h src/*.cxx src/components/*.cxx
  INCLUDE_DIRS
    ${Boost_INCLUDE_DIRS} ${TDAQ-COMMON_INCLUDE_DIRS}
  LINK_LIBRARIES
    ${Boost_LIBRARIES} ${TDAQ-COMMON_LIBRARIES} AthenaBaseComps AthenaKernel ByteStreamData
    AthenaMonitoringKernelLib ByteStreamCnvSvcBaseLib
    CxxUtils GaudiKernel xAODEventInfo StoreGateLib TrigKernel TrigSteeringEvent AthenaInterprocess)

# Install files from the package
atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
