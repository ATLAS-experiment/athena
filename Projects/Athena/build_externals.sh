#!/bin/bash
#
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Script building all the externals necessary for Athena.
#

# Set up the variables necessary for the script doing the heavy lifting.
ATLAS_PROJECT_DIR=$(cd $(dirname ${BASH_SOURCE[0]}) && pwd)
ATLAS_EXT_PROJECT_NAME="AthenaExternals"
ATLAS_BUILDTYPE="Release"
ATLAS_EXTRA_CMAKE_ARGS=(-DLCG_VERSION_NUMBER=110
                        -DLCG_VERSION_POSTFIX="_ATLAS_10"
                        -DCMAKE_CUDA_STANDARD=20 # See: ATLINFR-6204
                        -DATLAS_GAUDI_SOURCE="URL;https://gitlab.cern.ch/atlas/Gaudi/-/archive/v41r0.000/Gaudi-v41r0.000.tar.gz;URL_MD5;e3a0a34c35b026b047e1209d66e87e1f"
                        -DATLAS_ACTS_SOURCE="URL;https://github.com/acts-project/acts/releases/download/v49.0.0/acts-v49.0.0.tar.gz;https://acts-releases.web.cern.ch/acts/acts-v49.0.0.tar.gz;URL_HASH;SHA256=579bc6f688dd93007bd0cc8e5b83205d077eec2f91365f6a1b620e61b2fe90bb"
                        -DATLAS_ACTS_TRACCC_OPTION_PREFIX="ACTS_"
                        -DATLAS_GEOMODEL_SOURCE="URL;https://gitlab.cern.ch/GeoModelDev/GeoModel/-/archive/6.33.0/GeoModel-6.33.0.tar.bz2;URL_MD5;ae3706a0a617f04fd9260efb4800cd5f"
                        -DATLAS_VECMEM_SOURCE="URL;http://cern.ch/atlas-software-dist-eos/externals/vecmem/v1.31.0.tar.gz;https://github.com/acts-project/vecmem/archive/refs/tags/v1.31.0.tar.gz;URL_MD5;c2b1bcb8ec50452197913e169786b255"
                        -DATLAS_GEANT4_USE_LTO=TRUE
                        -DATLAS_VECGEOM_USE_LTO=TRUE
                        -DATLAS_GAUDI_USE_CUDA=TRUE
                        -DATLAS_ITKSW_ENDEC_SOURCE="URL;https://cern.ch/atlas-software-dist-eos/externals/itksw/endec-v4.4.0.tar.gz;https://gitlab.cern.ch/itksw/endec/-/archive/v4.4.0/endec-v4.4.0.tar.gz;URL_MD5;9650915d59f88b2bd31714c6909a5cd2")
ATLAS_EXTRA_MAKE_ARGS=()

# Let "the common script" do all the heavy lifting.
source "${ATLAS_PROJECT_DIR}/../../Build/AtlasBuildScripts/build_project_externals.sh"
