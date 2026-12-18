# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

atlas_subdir( L1MuonBarrel )

atlas_add_component( L1MuonBarrel
                     src/*.cxx src/components/*.cxx
                     LINK_LIBRARIES AthenaBaseComps StoreGateLib
                                    L1CTCommon
                                    xAODMuonViews xAODTrigL1Muon )

atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )

atlas_add_test( L1MuonBarrelConfig
                SCRIPT python -m L1MuonBarrel.L1MuonBarrelConfig
                POST_EXEC_SCRIPT noerror.sh
                PROPERTIES TIMEOUT 300
                LOG_IGNORE_PATTERN "ERROR Locating dev file" )

atlas_add_test( L1MuonBarrel_SectorLogicWordEncoder_test
                SOURCES test/SectorLogicWordEncoder_test.cxx
                        src/SectorLogicWordEncoder.cxx
                INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src
                LINK_LIBRARIES AthContainers L1CTCommon
                               xAODTrigL1Muon
                POST_EXEC_SCRIPT noerror.sh )
