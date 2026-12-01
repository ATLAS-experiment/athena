# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name:
atlas_subdir( TileDetDescr )

# External dependencies:
find_package( GeoModelCore )

# Component(s) in the package:
atlas_add_library( TileDetDescr
                   src/Tile*.cxx
                   PUBLIC_HEADERS TileDetDescr
                   LINK_LIBRARIES GeoModelCore::GeoModelKernel CaloIdentifier AthenaKernel Identifier 
                                  CaloDetDescrLib RDBAccessSvcLib AthenaBaseComps
                   PRIVATE_LINK_LIBRARIES AtlasDetDescr GaudiKernel TileIdentifier )


atlas_add_dictionary( TileDetDescrDict
                      TileDetDescr/TileDetDescrDict.h
                      TileDetDescr/selection.xml
                      LINK_LIBRARIES TileDetDescr)
