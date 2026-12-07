# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# @author Baptiste Ravina

atlas_subdir( TruthParticleLevelAnalysisAlgorithms )

find_package( ROOT COMPONENTS Core Physics )

atlas_add_library( TruthParticleLevelAnalysisAlgorithmsLib
  TruthParticleLevelAnalysisAlgorithms/*.h Root/*.cxx
  PUBLIC_HEADERS TruthParticleLevelAnalysisAlgorithms
  PRIVATE_INCLUDE_DIRS ${ROOT_INCLUDE_DIRS}
  LINK_LIBRARIES AsgTools AsgMessagingLib xAODBase xAODEventInfo xAODJet xAODMissingET xAODTruth PATCoreLib AnaAlgorithmLib AsgDataHandlesLib TruthUtils FourMomUtils SelectionHelpersLib
  PRIVATE_LINK_LIBRARIES ${ROOT_LIBRARIES} PATInterfaces xAODCore RootCoreUtils TauAnalysisToolsLib )

atlas_add_component( TruthParticleLevelAnalysisAlgorithms
  src/*.h src/*.cxx src/components/*.cxx
  LINK_LIBRARIES TruthParticleLevelAnalysisAlgorithmsLib )

atlas_install_python_modules( python/*.py )
atlas_install_data( data/* )

atlas_add_test( TestCPRunPL
   SCRIPT CPRun.py --text-config TruthParticleLevelAnalysisAlgorithms/test_configuration_Run2_PL.yaml -e 30 --input-list $ASG_TEST_FILE_MC
   POST_EXEC_SCRIPT noerror.sh
   PROPERTIES TIMEOUT 400 
)
