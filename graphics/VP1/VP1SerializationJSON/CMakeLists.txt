# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

atlas_subdir( VP1SerializationJSON )

find_package( nlohmann_json )
atlas_add_library( VP1SerializationJSON
   VP1SerializationJSON/*.h
   src/*.cxx
   PUBLIC_HEADERS VP1SerializationJSON
   LINK_LIBRARIES JSONEventDataSerializer nlohmann_json::nlohmann_json )

atlas_add_test( PRDCollectionsSerializer_test
   SOURCES test/PRDCollectionsSerializer_test.cxx
   LINK_LIBRARIES VP1SerializationJSON InDetPrepRawData
   POST_EXEC_SCRIPT noerror.sh )
