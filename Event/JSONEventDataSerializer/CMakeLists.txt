# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

atlas_subdir( JSONEventDataSerializer )

find_package( nlohmann_json )

atlas_add_library( JSONEventDataSerializer
   JSONEventDataSerializer/*.h
   src/*.cxx
   PUBLIC_HEADERS JSONEventDataSerializer
   LINK_LIBRARIES GeoPrimitives Identifier TrkPrepRawData nlohmann_json::nlohmann_json
   PRIVATE_LINK_LIBRARIES InDetPrepRawData MuonPrepRawData TrkSurfaces )

atlas_add_test( PRDSerializer_test
   SOURCES test/PRDSerializer_test.cxx
   LINK_LIBRARIES JSONEventDataSerializer InDetPrepRawData
   POST_EXEC_SCRIPT noerror.sh )
