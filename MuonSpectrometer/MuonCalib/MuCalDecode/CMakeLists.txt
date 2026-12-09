# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( MuCalDecode )

# External dependencies:
find_package( Boost )
find_package( tdaq-common COMPONENTS DataReader )

# Component(s) in the package:
atlas_add_library( MuCalDecodeLib
                   src/*.cxx
                   PUBLIC_HEADERS MuCalDecode
                   INCLUDE_DIRS ${TDAQ-COMMON_INCLUDE_DIRS} ${Boost_INCLUDE_DIRS}
                   LINK_LIBRARIES ${TDAQ-COMMON_LIBRARIES} ${Boost_LIBRARIES} )
