# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

atlas_subdir( L1MuonCondAlgs )

find_package( nlohmann_json )

atlas_add_component( L1MuonCondAlgs
                     src/*.cxx
                     src/components/*.cxx
                     LINK_LIBRARIES AthenaBaseComps AthenaKernel
                                    AthenaPoolUtilities GaudiKernel
                                    L1MuonCondData StoreGateLib
                                    nlohmann_json::nlohmann_json )

atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
