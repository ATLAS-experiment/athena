# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( InDetQuirkTracking )

# External dependencies:
find_package( Eigen )
find_package( ROOT COMPONENTS Core MathCore Minuit2 )

# Component(s) in the package:
atlas_add_library( InDetQuirkTrackingLib
                   src/*.cxx
                   PUBLIC_HEADERS InDetQuirkTracking
                   INCLUDE_DIRS ${ROOT_INCLUDE_DIRS} ${EIGEN_INCLUDE_DIRS}
                   PRIVATE_INCLUDE_DIRS src
                   LINK_LIBRARIES ${ROOT_LIBRARIES} ${EIGEN_LIBRARIES} AthenaBaseComps GaudiKernel
                                  GeoPrimitives InDetRecToolInterfaces StoreGateLib
                                  xAODTracking )

atlas_add_component( InDetQuirkTracking
                     src/components/*.cxx
                     LINK_LIBRARIES InDetQuirkTrackingLib )

# Test(s) in the package:
atlas_add_test( QuirkScanFitTool_test
                SOURCES test/QuirkScanFitTool_test.cxx
                INCLUDE_DIRS src ${EIGEN_INCLUDE_DIRS}
                LINK_LIBRARIES ${EIGEN_LIBRARIES} CxxUtils
                POST_EXEC_SCRIPT nopost.sh )

# Install files from the package:
atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
