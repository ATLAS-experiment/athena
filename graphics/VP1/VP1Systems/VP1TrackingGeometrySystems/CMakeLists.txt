# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( VP1TrackingGeometrySystems )

# External dependencies:
find_package( Coin3D )
find_package( Qt5 COMPONENTS Core Gui Widgets )
find_package( GeoModelCore )

# Generate UI files automatically:
set( CMAKE_AUTOUIC TRUE )
# Generate MOC files automatically:
set( CMAKE_AUTOMOC TRUE )
# Generate resource files automatically:
set( CMAKE_AUTORCC TRUE )
# to let CMake find .h files automatically-generated from .ui files
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Component(s) in the package:

atlas_add_library( VP1TrackingGeometrySystems VP1TrackingGeometrySystems/*.h src/*.h src/*.cxx src/*.qrc  
                   PUBLIC_HEADERS VP1TrackingGeometrySystems
                   PRIVATE_INCLUDE_DIRS ${COIN3D_INCLUDE_DIRS}
                   LINK_LIBRARIES GeoModelCore::GeoModelKernel TrkVolumes VP1Base GL
                   PRIVATE_LINK_LIBRARIES ${COIN3D_LIBRARIES} GeoPrimitives GaudiKernel MuonIdHelpersLib StoreGateLib TrkDetDescrInterfaces TrkDetDescrUtils TrkGeometry VP1HEPVis VP1Utils )

# Enable Qt support for cppcheck:
if( CMAKE_CXX_CPPCHECK )
   set_property( TARGET VP1TrackingGeometrySystems
      APPEND PROPERTY CXX_CPPCHECK "--library=qt" )
endif()

# Exercise recursive boolean conversion without starting the VP1 GUI.
atlas_add_test( TrackingVolumeToSoNode
   SOURCES test/TrackingVolumeToSoNode_test.cxx
   INCLUDE_DIRS ${COIN3D_INCLUDE_DIRS}
   LINK_LIBRARIES VP1TrackingGeometrySystems TrkGeometry TrkVolumes ${COIN3D_LIBRARIES}
   POST_EXEC_SCRIPT noerror.sh )

# Single-plane annuli must remain pickable from both sides and preserve holes/sectors.
atlas_add_test( TrackingGeometryDisc
   SOURCES test/TrackingGeometryDisc_test.cxx
   INCLUDE_DIRS ${COIN3D_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/src
   LINK_LIBRARIES VP1Utils TrkSurfaces GeoPrimitives ${COIN3D_LIBRARIES}
   POST_EXEC_SCRIPT noerror.sh )

# Classify actual builder volume names and inspect disabled display groups.
atlas_add_test( TrackingGeometryCategories
   SOURCES test/TrackingGeometryCategories_test.cxx
   INCLUDE_DIRS ${COIN3D_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/src
   LINK_LIBRARIES TrkGeometry TrkSurfaces GeoPrimitives ${COIN3D_LIBRARIES}
   POST_EXEC_SCRIPT noerror.sh )

# Retain unique subsystem counts and inventory across repeated traversals.
atlas_add_test( TrackingGeometryReport
   SOURCES test/TrackingGeometryReport_test.cxx
   INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src
   LINK_LIBRARIES Qt5::Core TrkGeometry TrkVolumes GeoPrimitives
   POST_EXEC_SCRIPT noerror.sh )

# Resolve picked instances and retain independent visibility for shared shapes.
atlas_add_test( TrackingGeometrySelection
   SOURCES test/TrackingGeometrySelection_test.cxx
   INCLUDE_DIRS ${COIN3D_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/src
   LINK_LIBRARIES Qt5::Core ${COIN3D_LIBRARIES}
   POST_EXEC_SCRIPT noerror.sh )
