# Copyright (C) 2002-2021 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( DumpEventDataToJSON )

# External dependencies:
find_package( nlohmann_json )
find_package( Acts COMPONENTS Core )

# Component(s) in the package:
atlas_add_component( DumpEventDataToJSON
   src/*.cxx
   src/components/*.cxx
   LINK_LIBRARIES ActsEventLib AthenaBaseComps CaloEvent GaudiKernel StoreGateLib TrkExInterfaces MuonPrepRawData InDetPrepRawData TrkTrack nlohmann_json::nlohmann_json JSONEventDataSerializer xAODCaloEvent xAODEgamma xAODEventInfo xAODJet xAODMuon xAODTau xAODTracking ActsGeometryInterfacesLib
   )

atlas_add_test( DumpEventDataToJSONPRDRegression_test
   SOURCES test/DumpEventDataToJSONPRDRegression_test.cxx
   LINK_LIBRARIES JSONEventDataSerializer InDetPrepRawData
   POST_EXEC_SCRIPT noerror.sh )

# Optional end-to-end regression test for developers with a suitable ESD.
# Configure WorkDir with
#   -DDUMP_EVENT_DATA_TO_JSON_TEST_FILE=/absolute/path/to/ESD.pool.root
# to enable it.
set( DUMP_EVENT_DATA_TO_JSON_TEST_FILE "" CACHE FILEPATH
   "ESD input for the DumpEventDataToJSON PRD integration test" )
if( DUMP_EVENT_DATA_TO_JSON_TEST_FILE )
   atlas_add_test( DumpEventDataToJSONPRDIntegration_test
      SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/test/DumpEventDataToJSONPRDIntegration_test.sh
         ${DUMP_EVENT_DATA_TO_JSON_TEST_FILE}
         ${CMAKE_CURRENT_SOURCE_DIR}/test/validate_prd_json.py
      POST_EXEC_SCRIPT noerror.sh
      PROPERTIES TIMEOUT 600 )
endif()

# Install files from the package:
atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
