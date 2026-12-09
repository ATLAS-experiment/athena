# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( MuonCalibStreamCnv )

# Component(s) in the package:
atlas_add_component( MuonCalibStreamCnv
                     src/*.cxx
                     src/components/*.cxx
                     LINK_LIBRARIES MuCalDecodeLib
                     AthenaBaseComps AthenaKernel GaudiKernel MdtCalibData MdtCalibInterfacesLib
                     MuonCablingData MuonCalibEvent MuonCalibStreamCnvSvcLib MuonIdHelpersLib
                     MuonPrepRawData MuonRDO MuonReadoutGeometry MuonTrigCoinData RPC_CondCablingLib
                     StoreGateLib xAODEventInfo )

# Install files from the package:
atlas_install_python_modules( python/*.py )
