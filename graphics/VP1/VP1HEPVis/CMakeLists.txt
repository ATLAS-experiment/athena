# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( VP1HEPVis )

# External dependencies:
find_package( Coin3D  )
#find_package( OpenGL ) # not needed for SLC6. But is it needed for Ubuntu?
if ( APPLE )
	find_package(OpenGL)
endif()

#message("VP1HEPVis: '${COIN3D_FOUND}' '${COIN3D_INCLUDE_DIRS}'
#'${COIN3D_LIBRARIES}' '${COIN3D_LIBRARY}' '${COIN3D_INCLUDE_DIR}' ")

# Component(s) in the package:
if ( APPLE )
	atlas_add_library( VP1HEPVis src/*.cxx
	   PUBLIC_HEADERS VP1HEPVis
	   INCLUDE_DIRS ${COIN3D_INCLUDE_DIRS}
	   LINK_LIBRARIES ${COIN3D_LIBRARIES} ${OPENGL_LIBRARIES} ${OPENGL_gl_LIBRARY} )
endif()
if ( UNIX AND NOT APPLE)
	atlas_add_library( VP1HEPVis src/*.cxx
	   PUBLIC_HEADERS VP1HEPVis
	   INCLUDE_DIRS ${COIN3D_INCLUDE_DIRS}
	   LINK_LIBRARIES ${COIN3D_LIBRARIES} ${OPENGL_LIBRARIES} GL )
endif()

# Audit actual renderer GL calls through ELF interposition on Linux. Primitive
# traversal checks run headlessly; GL state checks also run when DISPLAY exists.
if( UNIX AND NOT APPLE )
   # Verify every tessellated facet is outlined in GL and alternate representations,
   # capturing GL submissions without a context or X server.
   atlas_add_test( TessellatedOutline
      SOURCES test/TessellatedOutline_test.cxx
      LINK_LIBRARIES VP1HEPVis
      POST_EXEC_SCRIPT noerror.sh )
   target_link_options( VP1HEPVis_TessellatedOutline PRIVATE -Wl,--export-dynamic )

   find_package( X11 QUIET )
   if( X11_FOUND )
      atlas_add_test( RendererState
         SOURCES test/RendererState_test.cxx
         INCLUDE_DIRS ${X11_INCLUDE_DIR}
         LINK_LIBRARIES VP1HEPVis ${X11_LIBRARIES} ${CMAKE_DL_LIBS}
         POST_EXEC_SCRIPT noerror.sh )
      target_link_options( VP1HEPVis_RendererState PRIVATE -Wl,--export-dynamic )
   endif()
endif()

# Triangle winding must agree with normals on all tube walls and end faces.
atlas_add_test( TubsWinding
   SOURCES test/TubsWinding_test.cxx
   LINK_LIBRARIES VP1HEPVis
   POST_EXEC_SCRIPT noerror.sh )
