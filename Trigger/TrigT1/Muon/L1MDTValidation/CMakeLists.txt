################################################################################
# Package: L1MDTValidation
################################################################################

# Declare the package name:
atlas_subdir( L1MDTValidation )

atlas_add_component( L1MDTValidation
                     src/components/*.cxx src/*.cxx
                     LINK_LIBRARIES AthenaBaseComps AthenaKernel MuonTesterTreeLib MuonPRDTestLib MuonPRDTestR4Lib 
                     xAODMuonPrepData xAODTrigL1Muon L1MuonMDTToolsLib
                     )

# Install files from the package:
atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )
