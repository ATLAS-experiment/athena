# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( xAODMuonRawData )

# External dependencies:
find_package( xAODUtilities )

atlas_add_library( xAODMuonRawData
    xAODMuonRawData/*.h xAODMuonRawData/versions/*.h Root/*.cxx
    PUBLIC_HEADERS xAODMuonRawData
    LINK_LIBRARIES AthContainers xAODCore Identifier MuonStationIndexLib )

atlas_add_xaod_smart_pointer_dicts(
    INPUT xAODMuonRawData/selection.xml
    OUTPUT _selectionFile
    CONTAINERS "xAOD::MuonRDOContainer_v1"
               "xAOD::MmRDOContainer_v1"
               "xAOD::sTgcRDOContainer_v1"
               "xAOD::MuonRobHeaderContainer_v1" )

atlas_add_dictionary( xAODMuonRawDataDict
    xAODMuonRawData/xAODMuonRawDataDict.h
    ${_selectionFile}
    LINK_LIBRARIES xAODCore xAODMuonRawData
    EXTRA_FILES Root/dict/*.cxx )

# Generate CLIDs for the library explicitly.
atlas_generate_cliddb( xAODMuonRawData )

# Unit test of the interface (set/get, polymorphic views, flags)
atlas_add_test( ut_xAODMuonRawData
    SOURCES test/ut_xAODMuonRawData_test.cxx
    LINK_LIBRARIES AthContainers xAODMuonRawData
    POST_EXEC_SCRIPT nopost.sh )

# Unit test of the helpers (sorting, ROB header lookup) and of the per-chamber access to the sorted
# RDOs with the xAOD::ChamberViewer of xAODMuonViews (test only dependency)
atlas_add_test( ut_xAODMuonRawDataHelpers
    SOURCES test/ut_xAODMuonRawDataHelpers_test.cxx
    LINK_LIBRARIES AthContainers xAODMuonRawData xAODMuonViews
    POST_EXEC_SCRIPT nopost.sh )
