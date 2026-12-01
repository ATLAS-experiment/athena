# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

atlas_subdir( VP1WebSocket )

find_package( Qt5 COMPONENTS Core Network WebSockets )

set( CMAKE_AUTOMOC TRUE )

atlas_add_library( VP1WebSocket
   VP1WebSocket/*.h
   src/*.cxx
   PUBLIC_HEADERS VP1WebSocket
   LINK_LIBRARIES Qt5::Core Qt5::Network Qt5::WebSockets )

# Teach cppcheck about Qt keywords such as Q_OBJECT, Q_SLOTS and Q_SIGNALS.
if( CMAKE_CXX_CPPCHECK )
   set_property( TARGET VP1WebSocket
      APPEND PROPERTY CXX_CPPCHECK "--library=qt" )
endif()

foreach( testName
   JSONWebSocketServerConnection
   JSONWebSocketServerSystemCommand
   JSONWebSocketServerCollectionCommand
   JSONWebSocketServerDetailsRequest
   JSONWebSocketServerMalformedRequest
   JSONWebSocketServerApplicationInstance )
   atlas_add_test( ${testName}_test
      SOURCES test/${testName}_test.cxx
      LINK_LIBRARIES VP1WebSocket Qt5::Core Qt5::Network Qt5::WebSockets
      POST_EXEC_SCRIPT noerror.sh )
   if( CMAKE_CXX_CPPCHECK )
      set_property( TARGET VP1WebSocket_${testName}_test
         APPEND PROPERTY CXX_CPPCHECK "--library=qt" )
   endif()
endforeach()

atlas_install_data( web/* protocol/*/* )
