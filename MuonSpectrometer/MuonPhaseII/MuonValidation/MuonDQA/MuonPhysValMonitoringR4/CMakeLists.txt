################################################################################
# Package: MuonPhysValMonitoringR4
################################################################################

# Declare the package name:
atlas_subdir( MuonPhysValMonitoringR4 )

atlas_add_component( MuonPhysValMonitoringR4
                     src/components/*.cxx src/*.cxx
                     LINK_LIBRARIES AthenaBaseComps AthenaMonitoringKernelLib StoreGateLib GaudiKernel TruthUtils
                                    MuonStationIndexLib MuonTruthHelpers xAODBase xAODMuon xAODTruth )

# Install files from the package:
atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
atlas_install_runtime( scripts/*py POST_BUILD_CMD ${ATLAS_FLAKE8} )
