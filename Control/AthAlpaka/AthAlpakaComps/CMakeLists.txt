# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Set the name of the package.
atlas_subdir( AthAlpakaComps )

# External dependencies.
find_package( AthAlpakaUtilities )

# Component(s) in the package.
atlas_add_alpaka_component( AthAlpakaComps
   src/*.h src/*.cxx src/components/*.cxx
   LINK_LIBRARIES GaudiKernel AthAlpakaInterfacesLib AthenaBaseComps
                  AthenaKernel )

# Install files from the package.
atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
