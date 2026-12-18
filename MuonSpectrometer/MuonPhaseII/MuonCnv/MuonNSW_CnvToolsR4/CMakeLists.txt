# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( MuonNSW_CnvToolsR4 )

# External dependencies:
find_package( tdaq-common COMPONENTS eformat )

# Component(s) in the package:
atlas_add_component( MuonNSW_CnvToolsR4
                     src/*.cxx
                     src/components/*.cxx
                     INCLUDE_DIRS ${TDAQ-COMMON_INCLUDE_DIRS}
                     LINK_LIBRARIES ${TDAQ-COMMON_LIBRARIES} AthAllocators AthContainers AthenaBaseComps ByteStreamCnvSvcBaseLib
                                    ByteStreamData GaudiKernel MuonCablingData MuonCnvToolInterfacesLib MuonCondData MuonDigitContainer
                                    MuonIdHelpersLib MuonNSWCommonDecode MuonRDO MuonReadoutGeometryR4 NSWCalibToolsLib StoreGateLib
                                    xAODMuonRawData )

atlas_install_python_modules( python/*.py POST_BUILD_CMD ${ATLAS_FLAKE8} )

# Tests of the digit <-> xAOD RDO conversions with hand-made digits
foreach( _tech MM sTGC )
    atlas_add_test( testNswRdoCnv_${_tech}
                    SCRIPT python -m MuonNSW_CnvToolsR4.NswRdoCnvTest --tech ${_tech}
                    PRIVATE_WORKING_DIRECTORY
                    POST_EXEC_SCRIPT noerror.sh )
endforeach()

# Tests of the NSW bytestream decoding into xAOD RDOs against the legacy decoding: all ROBs, the ROBs of a list of ids
# and the modules of a list of hashes (the seeded decoding)
foreach( _tech MM sTGC )
    foreach( _mode all robIds hashIds )
        atlas_add_test( testNswRdoDecoding_${_tech}_${_mode}
                        SCRIPT python -m MuonNSW_CnvToolsR4.NswRdoDecodingTest --tech ${_tech} --mode ${_mode}
                        PRIVATE_WORKING_DIRECTORY
                        POST_EXEC_SCRIPT noerror.sh )
    endforeach()
endforeach()
