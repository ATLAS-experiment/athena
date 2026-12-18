################################################################################
# Package: MuonCalibMath
################################################################################

# Declare the package name:
atlas_subdir( MuonCalibMath )

# External dependencies:
find_package( ROOT COMPONENTS MathCore MathMore Core Tree Hist RIO )
find_package( CLHEP )
find_package( GeoModelCore )
find_package( Acts COMPONENTS Core)
# Component(s) in the package:
atlas_add_library( MuonCalibMath
                   src/*.cxx
                   PUBLIC_HEADERS MuonCalibMath
                   INCLUDE_DIRS ${CLHEP_INCLUDE_DIRS}
                   PRIVATE_INCLUDE_DIRS ${ROOT_INCLUDE_DIRS}
                   LINK_LIBRARIES Acts::Core GeoModelCore::GeoModelKernel GeoModelCore::GeoModelHelpers EventPrimitives AthenaKernel ${CLHEP_LIBRARIES}
                   PRIVATE_LINK_LIBRARIES ${ROOT_LIBRARIES} )

