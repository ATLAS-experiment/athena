# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Set the name of the package.
atlas_subdir( AthAlpakaInterfaces )

# External dependencies.
find_package( AthAlpakaUtilities )

# Components in the package.
# Header-only interface library. It depends on Alpaka publicly, so that any
# code linking against it can use AthAlpakaInterfaces/AlpakaTypes.h.
atlas_add_library( AthAlpakaInterfacesLib
   AthAlpakaInterfaces/*.h
   INTERFACE
   PUBLIC_HEADERS AthAlpakaInterfaces
   LINK_LIBRARIES GaudiKernel AthAlpaka::Alpaka )

# Install the CMake code from the package.
atlas_install_generic( cmake/AthAlpakaUtilitiesConfig.cmake
   DESTINATION ${CMAKE_INSTALL_CMAKEDIR} )
