# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( VP1GeometrySystems )

# External dependencies:
find_package( CLHEP )
find_package( Coin3D )
find_package( Qt5 COMPONENTS Core Gui Widgets Sql )
find_package( GeoModelCore )
if( APPLE )
  find_package(OpenGL)
endif()

# Headless visibility regression tests; no detector geometry or GUI is started.
atlas_add_test( ITkSelection
   SCRIPT python ${CMAKE_CURRENT_SOURCE_DIR}/test/ITkSelection_test.py
          --compiler ${CMAKE_CXX_COMPILER}
   POST_EXEC_SCRIPT noerror.sh )

# Find includes in corresponding build directories
set(CMAKE_INCLUDE_CURRENT_DIR ON)
# Generate UI files automatically:
# Note: add the "Widgets" component to "find_package( Qt5 ...)" if you have UI files, otherwise UIC, even if CMAKE_AUTOUIC is set to ON, is not run
set( CMAKE_AUTOUIC ON )
# Generate MOC files automatically:
set( CMAKE_AUTOMOC ON )
# Generate resource files automatically:
set( CMAKE_AUTORCC ON )

### Build the library.
# Remember: the auto-generated UI files are put under
# CMAKE_CURRENT_BINARY_DIR, so it needs to be added explicitly to the
# declaration of PRIVATE_INCLUDE_DIRS.

if(NOT BUILDVP1LIGHT)
atlas_add_library( VP1GeometrySystems
   VP1GeometrySystems/*.h src/*.cxx
   PUBLIC_HEADERS VP1GeometrySystems
   INCLUDE_DIRS ${COIN3D_INCLUDE_DIRS}
   PRIVATE_INCLUDE_DIRS ${CMAKE_CURRENT_BINARY_DIR}
   PRIVATE_DEFINITIONS ${CLHEP_DEFINITIONS}
   LINK_LIBRARIES ${COIN3D_LIBRARIES} GeoModelCore::GeoModelKernel MuonReadoutGeometry 
                  TruthUtils xAODTruth VP1Base GL Qt5::Core Qt5::Widgets
   PRIVATE_LINK_LIBRARIES ${CLHEP_LIBRARIES} GeoModelUtilities MuonReadoutGeometryR4 StoreGateLib
                          VP1HEPVis VP1Utils Qt5::Gui )

# Enable Qt support for cppcheck:
if( CMAKE_CXX_CPPCHECK )
   set_property( TARGET VP1GeometrySystems
      APPEND PROPERTY CXX_CPPCHECK "--library=qt" )
endif()

endif()
if(BUILDVP1LIGHT)
# Files
file(GLOB SOURCES src/DumpShape.cxx
                  src/VP1GeomUtils.cxx
                  src/VolumeTreeModel.cxx
                  src/GeoSysController.cxx
                  src/VP1GeometrySystem.cxx
                  src/ZappedVolumeListModel.cxx
                  src/PhiSectorManager.cxx
                  src/VisAttributes.cxx
                  src/VP1GeoFlags.cxx
                  src/VolumeHandle.cxx
                  src/VP1GeoTreeView.cxx
                  src/VolumeHandleSharedData.cxx
 )
file(GLOB HEADERS VP1GeometrySystems/PhiSectorManager.h
                      VP1GeometrySystems/ZappedVolumeListModel.h
                      VP1GeometrySystems/GeoSysController.h
                      VP1GeometrySystems/VP1GeometrySystem.h
                      VP1GeometrySystems/VP1GeoTreeView.h
                      VP1GeometrySystems/VolumeTreeModel.h
)

if( APPLE )
  atlas_add_library( VP1GeometrySystems
     ${HEADERS} ${SOURCES}
     PUBLIC_HEADERS VP1GeometrySystems
     INCLUDE_DIRS ${COIN3D_INCLUDE_DIRS} 
     PRIVATE_INCLUDE_DIRS ${CMAKE_CURRENT_BINARY_DIR}
     PRIVATE_DEFINITIONS ${CLHEP_DEFINITIONS}     
     LINK_LIBRARIES ${COIN3D_LIBRARIES} GeoModelCore::GeoModelKernel GeoModelDBManager GeoRead MuonReadoutGeometry TruthUtils xAODTruth VP1Base ${OPENGL_gl_LIBRARY} Qt5::Core Qt5::Widgets
     PRIVATE_LINK_LIBRARIES ${CLHEP_LIBRARIES} GeoModelUtilities GeoModelExamplesLib VP1HEPVis VP1Utils Qt5::Gui Qt5::Sql )
endif()
if( UNIX AND NOT APPLE )
  atlas_add_library( VP1GeometrySystems
    ${HEADERS} ${SOURCES}
    PUBLIC_HEADERS VP1GeometrySystems
    INCLUDE_DIRS ${COIN3D_INCLUDE_DIRS} 
    PRIVATE_INCLUDE_DIRS ${CMAKE_CURRENT_BINARY_DIR}
    PRIVATE_DEFINITIONS ${CLHEP_DEFINITIONS}
    LINK_LIBRARIES ${COIN3D_LIBRARIES} GeoModelCore::GeoModelKernel GeoModelDBManager GeoRead MuonReadoutGeometry TruthUtils xAODTruth VP1Base GL Qt5::Core Qt5::Widgets
    PRIVATE_LINK_LIBRARIES ${CLHEP_LIBRARIES} GeoModelUtilities GeoModelExamplesLib VP1HEPVis VP1Utils Qt5::Gui Qt5::Sql )
endif()
endif()

# Palette regression test requires no GUI or OpenGL context.
atlas_add_test( OutlineColourPalette
   SOURCES test/OutlineColourPalette_test.cxx
   LINK_LIBRARIES VP1GeometrySystems
   POST_EXEC_SCRIPT nopost.sh )

# Exercise the Coin scene graph with an offscreen Qt application.
atlas_add_test( ClippedShapePhiSectors
   SOURCES test/ClippedShapePhiSectors_test.cxx
   LINK_LIBRARIES VP1GeometrySystems VP1HEPVis
   ENVIRONMENT QT_QPA_PLATFORM=offscreen
   POST_EXEC_SCRIPT nopost.sh )

if( CMAKE_CXX_CPPCHECK )
   foreach( test_target VP1GeometrySystems_OutlineColourPalette
                        VP1GeometrySystems_ClippedShapePhiSectors )
      set_property( TARGET ${test_target}
         APPEND PROPERTY CXX_CPPCHECK "--library=qt" )
   endforeach()
endif()
