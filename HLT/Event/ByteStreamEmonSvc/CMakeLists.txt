# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( ByteStreamEmonSvc )

# External dependencies:
find_package( Boost COMPONENTS regex unit_test_framework )
find_package( tdaq COMPONENTS emon ohroot owl is omniORB4 omnithread oh )
find_package( ROOT COMPONENTS Hist )
find_package( tdaq-common COMPONENTS eformat webdaq webdaq-noroot )
find_package( nlohmann_json )

# Component(s) in the package:
atlas_add_component( ByteStreamEmonSvc
                     src/*.cxx src/components/*.cxx
                     INCLUDE_DIRS ${Boost_INCLUDE_DIRS} ${ROOT_INCLUDE_DIRS} ${TDAQ-COMMON_INCLUDE_DIRS} ${TDAQ_INCLUDE_DIRS} nlohmann_json::nlohmann_json
                     LINK_LIBRARIES ${Boost_LIBRARIES} ${ROOT_LIBRARIES} ${TDAQ-COMMON_LIBRARIES} ${TDAQ_LIBRARIES} AthenaBaseComps ByteStreamData CxxUtils GaudiKernel StoreGateLib PersistentDataModel ByteStreamCnvSvcBaseLib xAODEventInfo TrigConfData )
if( CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 16 )
  # Work around gcc bug https://gcc.gnu.org/bugzilla/show_bug.cgi?id=122197
  set_target_properties( ByteStreamEmonSvc PROPERTIES COMPILE_FLAGS " --param max-devirt-targets=1 " )
endif()


# Install files from the package:
atlas_install_python_modules( python/*.py )

atlas_add_test(
    test_extract_histogram_tag
    SOURCES test/test_extract_histogram_tag.cxx src/extract_histogram_tag.cxx
    POST_EXEC_SCRIPT noerror.sh
    INCLUDE_DIRS ${Boost_INCLUDE_DIRS}
    LINK_LIBRARIES ${Boost_LIBRARIES}
)
