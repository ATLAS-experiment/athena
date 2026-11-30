# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Module setting up Alpaka for the AthAlpaka packages and their clients.
#
# Packages using Alpaka should call find_package( AthAlpakaUtilities ), and not
# find_package( alpaka ) directly, so that the Alpaka backend would be selected
# consistently for all of them.
#

# Ensure mutual exclusion between GPU backends:
if( alpaka_ACC_GPU_CUDA_ENABLE AND alpaka_ACC_GPU_HIP_ENABLE )
   message( FATAL_ERROR "Both Alpaka CUDA and HIP backends enabled simultaneously. Only one GPU backend can be active." )
endif()

# Default to the CPU threads backend if no GPU backend was requested explicitly.
# This needs to happen before Alpaka is first found, as Alpaka's CMake code sets
# up the backend definitions based on these cache variables.
# The setting is forced, and the CPU backend is switched off when a GPU backend
# is requested, because the cache entry may already exist.
if( alpaka_ACC_GPU_CUDA_ENABLE OR alpaka_ACC_GPU_HIP_ENABLE )
   set( _athAlpakaCpuBackend OFF )
else()
   set( _athAlpakaCpuBackend ON )
endif()
set( alpaka_ACC_CPU_B_SEQ_T_THREADS_ENABLE ${_athAlpakaCpuBackend} CACHE BOOL
   "Enable the CPU threads backend of Alpaka" FORCE )
unset( _athAlpakaCpuBackend )

# GPU backends need their development kits / compilers
if( alpaka_ACC_GPU_CUDA_ENABLE AND NOT CMAKE_CUDA_COMPILER )
   message( FATAL_ERROR
      "The Alpaka CUDA backend was requested (alpaka_ACC_GPU_CUDA_ENABLE=ON) "
      "but no CUDA compiler was found. Make sure nvcc is on PATH, or reconfigure with -Dalpaka_ACC_GPU_CUDA_ENABLE=OFF." )
endif()
if( alpaka_ACC_GPU_HIP_ENABLE AND NOT CMAKE_HIP_COMPILER )
   message( FATAL_ERROR
      "The Alpaka HIP backend was requested (alpaka_ACC_GPU_HIP_ENABLE=ON) "
      "but no HIP compiler was found. Make sure hipcc is on PATH, or reconfigure with -Dalpaka_ACC_GPU_HIP_ENABLE=OFF." )
endif()

# Find Alpaka only once per project. Alpaka's CMake code creates a non-imported
# alpaka::alpaka target, and would add its settings to it again on every call.
if( NOT TARGET alpaka::alpaka )
   find_package( alpaka REQUIRED )
   # Treat the Alpaka headers as system headers in the client code. (Alpaka
   # only does this itself with BUILD_TESTING turned off, while it is turned
   # on by CTest in the ATLAS projects.)
   if( TARGET alpaka )
      set_target_properties( alpaka PROPERTIES SYSTEM TRUE )
   endif()
endif()

# Make sure that Alpaka was set up with one of the backends that
# AthAlpakaInterfaces/AlpakaTypes.h supports. Otherwise every client would only
# fail later, when it is compiled.
get_target_property( _athAlpakaDefinitions alpaka::alpaka
   INTERFACE_COMPILE_DEFINITIONS )
if( NOT ( "ALPAKA_ACC_CPU_B_SEQ_T_THREADS_ENABLED" IN_LIST _athAlpakaDefinitions
          OR "ALPAKA_ACC_GPU_CUDA_ENABLED" IN_LIST _athAlpakaDefinitions
          OR "ALPAKA_ACC_GPU_HIP_ENABLED" IN_LIST _athAlpakaDefinitions ) )
   message( FATAL_ERROR "Alpaka is not set up with a backend supported by "
      "AthAlpaka. Use the default CPU threads backend, or set "
      "alpaka_ACC_GPU_CUDA_ENABLE or alpaka_ACC_GPU_HIP_ENABLE." )
endif()
unset( _athAlpakaDefinitions )

# AthAlpaka::Alpaka: the target to link against to use Alpaka.
# AthAlpakaInterfacesLib and atlas_add_alpaka_component link it already.
# Don't link alpaka::alpaka: it isn't an imported target, so ATLAS libraries
# can't depend on it publicly. With a GPU backend, plain C++ files get
# ALPAKA_HOST_ONLY: they can use Alpaka's host API, but not launch kernels.
# WorkDirs get the same target from Projects/Athena/cmake/PreConfig.cmake.in.
if( NOT TARGET AthAlpaka::Alpaka )
   add_library( AthAlpaka::Alpaka INTERFACE IMPORTED GLOBAL )
   target_link_libraries( AthAlpaka::Alpaka INTERFACE alpaka::alpaka )
   if( alpaka_ACC_GPU_CUDA_ENABLE OR alpaka_ACC_GPU_HIP_ENABLE )
      target_compile_definitions( AthAlpaka::Alpaka INTERFACE
         $<$<COMPILE_LANGUAGE:CXX>:ALPAKA_HOST_ONLY> )
   endif()
endif()

# Function building a component that uses Alpaka. It takes the arguments of
# atlas_add_component, plus DEVICE_SOURCES: the files that launch Alpaka
# kernels. With a GPU backend these are compiled by the GPU compiler; a file
# missing from the list breaks GPU builds, even though CPU builds work.
# DEVICE_SOURCES are added to the component automatically; a wildcard among
# the sources may match them too. Example: AthExAlpaka/CMakeLists.txt.
#
function( atlas_add_alpaka_component libName )
   # Parse the arguments. All keywords that a component accepts are declared,
   # so that they can be given before or after DEVICE_SOURCES.
   set( _passedOnArgs INCLUDE_DIRS PRIVATE_INCLUDE_DIRS DEFINITIONS
      PRIVATE_DEFINITIONS PRIVATE_LINK_LIBRARIES )
   cmake_parse_arguments( ARG "NOCLIDDB" "GENCONF_PRELOAD"
      "DEVICE_SOURCES;LINK_LIBRARIES;${_passedOnArgs}" ${ARGN} )
   set( _extraArgs )
   if( ARG_NOCLIDDB )
      list( APPEND _extraArgs NOCLIDDB )
   endif()
   foreach( _arg GENCONF_PRELOAD ${_passedOnArgs} )
      if( DEFINED ARG_${_arg} )
         list( APPEND _extraArgs ${_arg} ${ARG_${_arg}} )
      endif()
   endforeach()

   # Build the component, from its sources and its device sources.
   atlas_add_component( ${libName} ${ARG_UNPARSED_ARGUMENTS}
      ${ARG_DEVICE_SOURCES} ${_extraArgs}
      LINK_LIBRARIES ${ARG_LINK_LIBRARIES} AthAlpaka::Alpaka )

   # Compile the device code with the GPU backend's language.
   if( ARG_DEVICE_SOURCES )
      if( alpaka_ACC_GPU_CUDA_ENABLE )
         set_source_files_properties( ${ARG_DEVICE_SOURCES}
            PROPERTIES LANGUAGE CUDA )
      elseif( alpaka_ACC_GPU_HIP_ENABLE )
         set_source_files_properties( ${ARG_DEVICE_SOURCES}
            PROPERTIES LANGUAGE HIP )
      endif()
   endif()
endfunction( atlas_add_alpaka_component )
