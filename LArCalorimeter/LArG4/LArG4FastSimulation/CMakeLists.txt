# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( LArG4FastSimulation )

# External dependencies:
find_package( CLHEP )
find_package( Geant4 )
find_package( GeoModelCore )

# Component(s) in the package:
atlas_add_library( LArG4FastSimulation
                   src/*.cxx
                   src/components/*.cxx
                   OBJECT
                   NO_PUBLIC_HEADERS
                   PRIVATE_INCLUDE_DIRS ${GEANT4_INCLUDE_DIRS} ${CLHEP_INCLUDE_DIRS}
                   PRIVATE_LINK_LIBRARIES ${GEANT4_LIBRARIES} ${CLHEP_LIBRARIES} GeoModelCore::GeoModelKernel AtlasHepMCLib TruthUtils GaudiKernel 
                                            StoreGateLib GeoSpecialShapes LArG4Code LArReadoutGeometry LArSimEvent 
                                            G4AtlasToolsLib GeoPrimitives LArG4ShowerLibSvcLib RDBAccessSvcLib 
                                            GeoModelInterfaces GeoModelUtilities)
set_target_properties( LArG4FastSimulation PROPERTIES INTERPROCEDURAL_OPTIMIZATION ${ATLAS_GEANT4_USE_LTO} )

# Install files from the package:
atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )

