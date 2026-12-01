# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# @author Nils Krumnack

atlas_subdir( ColumnarMode )

# This is a hold-over from the previous implementation and should be
# removed once the transition to the dual-library setup is done: Allow
# switching the columnar access mode via a cmake variable. This is
# numeric as we may want to try multiple modes and this makes it easy to
# add more modes and pass them through to the preprocessor for
# conditional compilation.
SET (COLUMNAR_DEFAULT_ACCESS_MODE 0 CACHE STRING "access mode for columnar components (0: xaod, 2: array-columnar, 100: xaod-array-columnar)")

# Perform some sanity checks on the columnar mode lists. This is
# happening here once for all packages, so that we are guaranteed to get
# a valid columnar mode configuration before we try to compile anything.
if (NOT DEFINED COLUMNAR_MODE_NAME_LIST)
  message(FATAL_ERROR "the COLUMNAR_MODE_NAME_LIST variable is not defined in the project configuration")
endif()
if (NOT DEFINED COLUMNAR_MODE_SUFFIX_LIST)
  message(FATAL_ERROR "the COLUMNAR_MODE_SUFFIX_LIST variable is not defined in the project configuration")
endif()
list(LENGTH COLUMNAR_MODE_NAME_LIST LENGTH_NAMES)
list(LENGTH COLUMNAR_MODE_SUFFIX_LIST LENGTH_SUFFIXES)
if (${LENGTH_NAMES} EQUAL 0)
  message(FATAL_ERROR "COLUMNAR_MODE_NAME_LIST is empty or not set")
endif()
if (${LENGTH_SUFFIXES} EQUAL 0)
  # If there is just a single mode, then the suffix is likely an empty
  # string, which evaluates to a length zero list. That is fine, since
  # with `ZIP_LISTS` we will retrieve the suffix as an empty string.
  if (${LENGTH_NAMES} GREATER 1)
    message(FATAL_ERROR "COLUMNAR_MODE_SUFFIX_LIST is empty or not set")
  endif()
elseif(NOT ${LENGTH_SUFFIXES} EQUAL ${LENGTH_NAMES}) 
  message(FATAL_ERROR "COLUMNAR_MODE_SUFFIX_LIST length does not match COLUMNAR_MODE_NAME_LIST length: ${LENGTH_SUFFIXES} vs ${LENGTH_NAMES}")
endif()

foreach (CMODE_NAME CMODE_SUFFIX IN ZIP_LISTS COLUMNAR_MODE_NAME_LIST COLUMNAR_MODE_SUFFIX_LIST)

  message ("Building ColumnarMode with columnar mode ${CMODE_NAME} and suffix ${CMODE_SUFFIX}")

  # Add the shared library for the current columnar mode.
  atlas_add_library (ColumnarModeLib${CMODE_SUFFIX}
    ColumnarMode/*.h
    INTERFACE
    PUBLIC_HEADERS ColumnarMode
    DEFINITIONS COLUMNAR_MODE_SUFFIX=${CMODE_SUFFIX} COLUMNAR_MODE_NAME=${CMODE_NAME})

endforeach()
