# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( InDetPhysValMonitoring )

# External dependencies:
find_package( ROOT COMPONENTS Core Tree MathCore Hist RIO EG )
find_package( Boost COMPONENTS unit_test_framework )
find_package( XercesC )

# Component(s) in the package:
atlas_add_library( InDetPhysValMonitoringLib
                   src/*.cxx
                   PUBLIC_HEADERS InDetPhysValMonitoring
                   PRIVATE_INCLUDE_DIRS ${ROOT_INCLUDE_DIRS} ${XercesC_INCLUDE_DIRS}
		   LINK_LIBRARIES ActsGeometryInterfacesLib AthenaBaseComps AthenaKernel AthenaMonitoringLib AtlasDetDescr BeamSpotConditionsData CxxUtils GaudiKernel InDetIdentifier InDetTrackSelectionToolLib InDetTruthVertexValidationLib MCTruthClassifierLib TrkValHistUtils TRT_ReadoutGeometry xAODBase xAODEventInfo xAODJet xAODTracking xAODTruth InDetTrackSystematicsToolsLib InDetRecToolInterfaces TrkTruthTrackInterfaces FourMomUtils
                   PRIVATE_LINK_LIBRARIES ${ROOT_LIBRARIES} ${XercesC_LIBRARIES} AsgAnalysisInterfaces AsgTools AthContainers EventPrimitives GeoPrimitives InDetPrepRawData InDetRIO_OnTrack PATCoreAcceptLib PathResolver StoreGateLib TrkEventPrimitives TrkExInterfaces TrkParameters TrkSurfaces TrkToolInterfaces TrkTrack TruthUtils )

if( CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 16 )
  # Work around gcc bug https://gcc.gnu.org/bugzilla/show_bug.cgi?id=122197
  set_target_properties( InDetPhysValMonitoringLib PROPERTIES COMPILE_FLAGS " --param max-devirt-targets=1 " )
endif()

atlas_add_component( InDetPhysValMonitoring
                     src/components/*.cxx
                     LINK_LIBRARIES InDetPhysValMonitoringLib )

# Install files from the package:
atlas_install_python_modules( python/*.py )
atlas_install_joboptions( share/*.txt )
atlas_install_runtime( share/*.xml share/*.dtd share/*.xsd share/*.json share/*.txt)
atlas_install_scripts( scripts/*.py scripts/histdef_bookkeep/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
atlas_install_scripts( share/test_*.sh share/clean_up_outdir.sh)

# build postprocessing program 
atlas_add_executable( postProcessIDPVMHistos util/postProcessIDPVMHistos.cxx 
        INCLUDE_DIRS ${ROOT_INCLUDE_DIRS} 
        LINK_LIBRARIES ${ROOT_LIBRARIES} InDetPhysValMonitoringLib )
        
atlas_add_test( SingleHistogramDefinition_test
                SOURCES
                test/SingleHistogramDefinition_test.cxx
                INCLUDE_DIRS ${Boost_INCLUDE_DIRS}
                LINK_LIBRARIES ${Boost_LIBRARIES} InDetPhysValMonitoringLib
                POST_EXEC_SCRIPT noerror.sh
)

atlas_add_test( HistogramDefinitionSvc_test
                SOURCES
                test/HistogramDefinitionSvc_test.cxx
                INCLUDE_DIRS ${Boost_INCLUDE_DIRS} ${ROOT_INCLUDE_DIRS}
                LINK_LIBRARIES ${Boost_LIBRARIES} ${ROOT_LIBRARIES} CxxUtils TestTools InDetPhysValMonitoringLib
                POST_EXEC_SCRIPT noerror.sh
)

atlas_add_test( XmlEntityInclusion_test
                SOURCES
                test/XmlEntityInclusion_test.cxx
                INCLUDE_DIRS ${Boost_INCLUDE_DIRS} ${ROOT_INCLUDE_DIRS}
                LINK_LIBRARIES ${Boost_LIBRARIES} ${ROOT_LIBRARIES} CxxUtils TestTools InDetPhysValMonitoringLib
                POST_EXEC_SCRIPT noerror.sh
)

atlas_add_test( InDetPlotBase_test
                SOURCES
                test/InDetPlotBase_test.cxx
                INCLUDE_DIRS ${Boost_INCLUDE_DIRS} ${ROOT_INCLUDE_DIRS}
                LINK_LIBRARIES ${Boost_LIBRARIES} ${ROOT_LIBRARIES} CxxUtils TestTools xAODTracking InDetPhysValMonitoringLib
                POST_EXEC_SCRIPT noerror.sh
)

atlas_add_test( ValidateXml_test
                SCRIPT "xmllint ${CMAKE_CURRENT_SOURCE_DIR}/share/InDetPVMPlotDefRun2.xml --schema ${CMAKE_CURRENT_SOURCE_DIR}/share/hdefSchema.xsd --loaddtd --noent --noout"
                POST_EXEC_SCRIPT noerror.sh
)


