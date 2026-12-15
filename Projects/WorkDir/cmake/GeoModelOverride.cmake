# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Project file for building a custom version of GeoModel against an
# installed ATLAS release/nightly.

set(ATLAS_GEOMODEL_SOURCE_DIR "" CACHE PATH "Optional local GeoModel source directory")

# The section below will configure an inline build of ACTS with a
# user-configured source directory. The ACTS build artifacts will be
# located inside the build directory of the current project.
if(IS_DIRECTORY ${ATLAS_GEOMODEL_SOURCE_DIR})
  message(STATUS "Using GeoModel from: ${ATLAS_GEOMODEL_SOURCE_DIR}")

  include(FetchContent)

  # ACTS build configutation.
  # This should be consistent with the configruation in the externals [1].
  #
  # [1]: https://gitlab.cern.ch/atlas/atlasexternals/-/blob/main/External/GeoModel/CMakeLists.txt
  set(GEOMODEL_BUILD_TOOLS ON CACHE BOOL "Build GeoModelTools")
  

  # We need to set the library output directories to match the
  # expected location of the Athena build. Since the Athena CMake code
  # has not derived this yet at this point, we need to resort to the
  # `Project_PLATFORM` environment variable which is set by asetup /
  # the nightly's `setup.sh`.
  set(GEOMODEL_BUILD_PLATFORM "$ENV{${ATLAS_PROJECT}_PLATFORM}" CACHE STRING "Platform name used by the Acts build")

  set(CMAKE_INSTALL_BINDIR "bin" CACHE STRING "")
  set(CMAKE_INSTALL_INCLUDEDIR "include" CACHE STRING "")
  message(STATUS "die CASSY ${CMAKE_INSTALL_INCLUDEDIR}")
  set(CMAKE_INSTALL_LIBDIR "lib" CACHE STRING "")
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY
    "${PROJECT_BINARY_DIR}/${GEOMODEL_BUILD_PLATFORM}/${CMAKE_INSTALL_LIBDIR}" CACHE PATH "" )
  set("${PROJECT_BINARY_DIR}/${GEOMODEL_BUILD_PLATFORM}/${CMAKE_INSTALL_BINDIR}" CACHE PATH "")

  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY
    "${PROJECT_BINARY_DIR}/${GEOMODEL_BUILD_PLATFORM}/${CMAKE_INSTALL_LIBDIR}" CACHE PATH "" )

 

  # This causes `FetchContent` to use the specified source directory
  # instead of obtaining the source code remotely
  set(FETCHCONTENT_SOURCE_DIR_GEOMODEL "${ATLAS_GEOMODEL_SOURCE_DIR}" CACHE PATH "")

  # This instructs CMake to intercept any calls to `find_package(GeoModel)`.
  # The first call will trigger the `FetchContent` initialization and make
  # all GeoModel targets available for building.
  FetchContent_Declare(GeoModel
    SYSTEM
    OVERRIDE_FIND_PACKAGE
  )

  # OVERRIDE_FIND_PACKAGE only intercepts find_package(GeoModel). Acts and
  # most Athena packages ask for the sub-projects (GeoModelCore, GeoModelIO,
  # GeoModelTools) instead, which would otherwise pick up the release's
  # GeoModel and clash with the local build. Redirect those as well, so that
  # whichever is requested first triggers the inline build of the local copy.
  include("${ATLAS_GEOMODEL_SOURCE_DIR}/cmake/GeoModel-version.cmake")
  foreach(_gmPkg GeoModelCore GeoModelIO GeoModelTools)
    string(TOLOWER ${_gmPkg} _gmPkgLower)
    file(WRITE "${CMAKE_FIND_PACKAGE_REDIRECTS_DIR}/${_gmPkgLower}-config.cmake"
      "include(FetchContent)\n"
      "FetchContent_MakeAvailable(GeoModel)\n"
      "set(${_gmPkg}_VERSION \"${GeoModel_VERSION}\")\n")
    file(WRITE "${CMAKE_FIND_PACKAGE_REDIRECTS_DIR}/${_gmPkgLower}-config-version.cmake"
      "set(PACKAGE_VERSION \"${GeoModel_VERSION}\")\n"
      "set(PACKAGE_VERSION_COMPATIBLE TRUE)\n"
      "set(PACKAGE_VERSION_EXACT TRUE)\n")
  endforeach()
  unset(_gmPkg)
  unset(_gmPkgLower)
endif()