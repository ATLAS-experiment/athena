# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( ActsGeometry )

# External dependencies:
find_package( Acts COMPONENTS Core PluginJson PluginGeoModel PluginDetray)
find_package( Boost )
find_package( CLHEP )
find_package( GeoModelCore )
find_package( GeoModelTools )
find_package( ROOT COMPONENTS Core Tree RIO )
find_package( TBB )
find_package( traccc )

# Component(s) in the package:
atlas_add_library( ActsGeometryLib
                   src/ActsDetectorElement.cxx
                   src/ActsLayerBuilder.cxx
                   src/ActsStrawLayerBuilder.cxx
                   src/ActsHGTDLayerBuilder.cxx                   
                   src/CaloSurfaceTags.cxx
                   src/ContextUtility.cxx
                   src/CylinderUtils.cxx
                   src/util/*.cxx
                   PUBLIC_HEADERS ActsGeometry
                   INCLUDE_DIRS ${Boost_INCLUDE_DIRS} ${ROOT_INCLUDE_DIRS} ${TBB_INCLUDE_DIRS}
                   LINK_LIBRARIES ${Boost_LIBRARIES} ${ROOT_LIBRARIES} ${TBB_LIBRARIES}
                   Acts::Core
                   ActsCalibBase
                   ActsGeometryInterfacesLib
                   ActsGeoUtils
                   ActsInteropLib
                   Acts::PluginJson
                   Acts::PluginGeoModel
                   AthenaBaseComps
                   AthenaKernel
                   CaloDetDescrLib
                   CaloDetDescrUtils
                   CaloGeoHelpers
                   GaudiKernel
                   GeoModelUtilities
                   GeoPrimitives
                   HGTD_Identifier
                   HGTD_ReadoutGeometry
                   Identifier
                   InDetIdentifier
                   InDetReadoutGeometry
                   MagFieldConditions
                   StoreGateLib
                   TRT_ReadoutGeometry
                   SCT_ReadoutGeometry
                   TrkSurfaces
                   xAODMeasurementBase
                   PRIVATE_LINK_LIBRARIES
                   TrkGeometry
                   BeamPipeGeoModelLib
                   # DetraySurfaceGridPolicy, attached to the ITk layers
                   Acts::PluginDetray
                   )

atlas_add_component( ActsGeometry
                     src/WriteTrackingGeometry.cxx
                     src/ActsWriteTrackingGeometryTransforms.cxx
                     src/ExtrapolationTool.cxx
                     src/ActsCaloTrackingVolumeBuilder.cxx
                     src/ITkMaterialDecoratorTool.cxx
                     src/TrackingGeometrySvc.cxx
                     src/TrackingGeoAlignVisitor.cxx
                     src/ActsVolumeIdToDetectorElementCollectionMappingAlg.cxx
                     src/BeamPipeBlueprintNodeBuilder.cxx
                     src/HgtdBlueprintNodeBuilder.cxx
                     src/ItkBlueprintNodeBuilder.cxx
                     src/CaloBlueprintNodeBuilder.cxx
                     src/SimpleCaloMaterialDecorator.cxx
                     src/components/*.cxx
                     INCLUDE_DIRS ${CLHEP_INCLUDE_DIRS} ${ROOT_INCLUDE_DIRS} ${Boost_INCLUDE_DIRS}
                     LINK_LIBRARIES ${Boost_LIBRARIES} ${CLHEP_LIBRARIES} ${ROOT_LIBRARIES}
                     Acts::PluginDetray
                     GeoModelCore::GeoModelKernel
                     GeoModelTools::GeoModelValidation
                     traccc::core
                     AthDeviceInterfacesLib
                     ActsGeometryInterfacesLib
                     ActsGeometryLib
                     ActsInteropLib
                     EventPrimitives
                     GeoPrimitives
                     AthenaBaseComps
                     AthenaKernel
                     CaloDetDescrLib
                     CxxUtils
                     EventInfo
                     GaudiKernel
                     StoreGateLib
                     TRT_ReadoutGeometry
                     TrkGeometry
                     TrkParameters
                     TrkSurfaces
                     Acts::PluginGeoModel
                     PathResolver
                     BeamPipeGeoModelLib
                    )

# Install files from the package:
atlas_install_joboptions( scripts/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
atlas_install_scripts( test/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )

if ( NOT "${CMAKE_BUILD_TYPE}" STREQUAL "Debug" )
  # Disable these tests in the debug build --- they take too long to run.
  # Build the Gen3 tracking geometry and propagate particles through it.
  atlas_add_test( ITkGen3PropagationTest
                  PROPERTIES TIMEOUT 2000
                  PRIVATE_WORKING_DIRECTORY
                  SCRIPT ActsITkTest.py --gen3 --build-detray
                  POST_EXEC_SCRIPT noerror.sh)
  atlas_add_test( ITkCaloGen3PropagationTest
                  PROPERTIES TIMEOUT 2000
                  PRIVATE_WORKING_DIRECTORY
                  SCRIPT ActsITkCaloTest.py --gen3
                  POST_EXEC_SCRIPT noerror.sh)
  atlas_add_test( ITkMuonCaloGen3PropagationTest
                  PROPERTIES TIMEOUT 2000
                  PRIVATE_WORKING_DIRECTORY
                  SCRIPT ActsITkMuonCaloTest.py --build-detray
                  POST_EXEC_SCRIPT noerror.sh)
  atlas_add_test( GeometryEnvelopeTest
                  PROPERTIES TIMEOUT 2000
                  PRIVATE_WORKING_DIRECTORY
                  SCRIPT ActsEnvelopeTest.py
                  POST_EXEC_SCRIPT noerror.sh)
endif()

atlas_add_test( CylinderUtils_test
                SOURCES test/CylinderUtils_test.cxx
                LINK_LIBRARIES ActsGeometryLib
                POST_EXEC_SCRIPT noerror.sh)
