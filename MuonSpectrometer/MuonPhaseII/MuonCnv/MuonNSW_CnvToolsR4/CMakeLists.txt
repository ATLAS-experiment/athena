# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( MuonNSW_CnvToolsR4 )

# Component(s) in the package:
atlas_add_component( MuonNSW_CnvToolsR4
                     src/*.cxx
                     src/components/*.cxx
                     LINK_LIBRARIES AthAllocators AthContainers AthenaBaseComps GaudiKernel MuonCablingData MuonDigitContainer
                                    MuonIdHelpersLib MuonRDO NSWCalibToolsLib StoreGateLib xAODMuonRawData )

atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )

# Tests of the digit <-> xAOD RDO conversions with hand-made digits
foreach( _tech MM sTGC )
    atlas_add_test( testNswRdoCnv_${_tech}
                    SCRIPT python -m MuonNSW_CnvToolsR4.NswRdoCnvTest --tech ${_tech}
                    PRIVATE_WORKING_DIRECTORY
                    POST_EXEC_SCRIPT noerror.sh )
endforeach()
