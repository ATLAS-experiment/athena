# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( ActsEgammaTracking )

# External dependencies:
find_package( Acts COMPONENTS Core )

# Component(s) in the package:
atlas_add_component( ActsEgammaTracking
                     src/*.h src/*.cxx
                     src/components/*.cxx
                     LINK_LIBRARIES
                       Acts::Core
                       ActsEventLib
                       ActsGeometryInterfacesLib
                       ActsGeometryLib
                       ActsInteropLib
                       AthContainers
                       AthenaBaseComps
                       CaloDetDescrLib
                       CaloGeoHelpers
                       FourMomUtils
                       GaudiKernel
                       GeoPrimitives
                       StoreGateLib
                       egammaInterfacesLib
                       egammaRecEvent
                       egammaUtils
                       xAODCaloEvent
                       xAODEgamma
                       xAODTracking )

# Install files from the package:
atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
