# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( MuonCombinePatternTools )

# Component(s) in the package:
atlas_add_component( MuonCombinePatternTools
                     src/*.cxx
                     src/components/*.cxx
                     LINK_LIBRARIES AthenaBaseComps GaudiKernel MuonHoughPatternEvent MuonRecToolInterfaces MuonIdHelpersLib StoreGateLib MuonRecHelperToolsLib CxxUtils MuonReadoutGeometry MuonPattern MuonPrepRawData TrkSurfaces TrkParameters )
