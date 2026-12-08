# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

atlas_subdir( L1MuonCondData )

find_package( nlohmann_json )

atlas_add_library( L1MuonCondData
                   src/*.cxx
                   PUBLIC_HEADERS L1MuonCondData
                   LINK_LIBRARIES AthenaBaseComps AthenaKernel GaudiKernel
                                  nlohmann_json::nlohmann_json )

atlas_add_test( L1MuonS1TGC_TgcCoincidenceWindow_test
  SOURCES test/TgcCoincidenceWindow_test.cxx
  LINK_LIBRARIES GaudiKernel L1MuonCondData nlohmann_json::nlohmann_json
  POST_EXEC_SCRIPT noerror.sh )

atlas_add_test( L1MuonS1TGC_TgcPreCoincidenceWindow_test
  SOURCES test/TgcPreCoincidenceWindow_test.cxx
  LINK_LIBRARIES GaudiKernel L1MuonCondData nlohmann_json::nlohmann_json
  POST_EXEC_SCRIPT noerror.sh )
