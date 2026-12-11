# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( InDetTruthAlgs )

# Component(s) in the package:
atlas_add_component( InDetTruthAlgs
                     src/*.cxx
                     src/components/*.cxx
                     LINK_LIBRARIES AthContainers AthLinks AthenaBaseComps StoreGateLib GaudiKernel GeneratorObjects
                                    InDetSimData InDetPrepRawData InDetReadoutGeometry TrkSpacePoint
                                    TrkTruthData TrkToolInterfaces TrkTrack InDetTruthInterfaces
                                    xAODInDetMeasurement )
