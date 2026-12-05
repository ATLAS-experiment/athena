# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Declare the package name.
atlas_subdir( L1CTCommon )

# Component(s) in the package.
atlas_add_library( L1CTCommon
                   L1CTCommon/*.h
                   INTERFACE
                   PUBLIC_HEADERS L1CTCommon )
