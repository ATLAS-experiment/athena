# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( TauDQA )

find_package( ROOT COMPONENTS Core RIO Tree Physics )

# Component(s) in the package:
atlas_add_component( TauDQA
   src/*.h src/*.cxx src/components/*.cxx
   INCLUDE_DIRS ${ROOT_INCLUDE_DIRS}
   LINK_LIBRARIES ${ROOT_LIBRARIES} AthenaMonitoringKernelLib AthenaMonitoringLib TauAnalysisToolsLib TrkValHistUtils xAODTau )

atlas_install_python_modules( python/*.py )
atlas_install_scripts( test/*.sh )
atlas_install_scripts( share/test_*.sh )
atlas_install_scripts( scripts/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
