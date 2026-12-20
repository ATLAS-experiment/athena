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
                        -DLCG_VERSION_POSTFIX="_ATLAS_12"
                        -DCMAKE_CUDA_STANDARD=20 # See: ATLINFR-6204
                        -DATLAS_GAUDI_SOURCE="URL;https://gitlab.cern.ch/atlas/Gaudi/-/archive/v41r1.001/Gaudi-v41r1.001.tar.gz;URL_MD5;71ff6fd048a7e3bebf90780a3865fd55"
                        -DATLAS_ACTS_SOURCE="URL;https://github.com/acts-project/acts/releases/download/v49.1.0/acts-v49.1.0.tar.gz;https://acts-releases.web.cern.ch/acts/acts-v49.1.0.tar.gz;URL_HASH;SHA256=45e28464dd1ce6426687d235c94a0697334e2b48fe82bc48fe8971efa9da6369"
                        -DATLAS_ACTS_TRACCC_OPTION_PREFIX="ACTS_"
                        -DATLAS_GEOMODEL_SOURCE="URL;https://gitlab.cern.ch/GeoModelDev/GeoModel/-/archive/6.34.0/GeoModel-6.34.0.tar.bz2;URL_MD5;44531b75154b225d4180cc85ba98d5cd"
                        -DATLAS_VECMEM_SOURCE="URL;http://cern.ch/atlas-software-dist-eos/externals/vecmem/v1.31.0.tar.gz;https://github.com/acts-project/vecmem/archive/refs/tags/v1.31.0.tar.gz;URL_MD5;c2b1bcb8ec50452197913e169786b255"
                        -DATLAS_GEANT4_USE_LTO=TRUE
                        -DATLAS_VECGEOM_USE_LTO=TRUE
                        -DATLAS_GAUDI_USE_CUDA=TRUE
                        -DATLAS_ITKSW_ENDEC_SOURCE="URL;https://atlas-software-dist-eos.web.cern.ch/atlas-software-dist-eos/externals/itksw/endec-v5.0.0.tar.gz;https://gitlab.cern.ch/itksw/endec/-/archive/v5.0.0/endec-v5.0.0.tar.gz;URL_MD5;a8fec045874ccff5b9000ab17cb12857")
ATLAS_EXTRA_MAKE_ARGS=()

# Let "the common script" do all the heavy lifting.
source "${ATLAS_PROJECT_DIR}/../../Build/AtlasBuildScripts/build_project_externals.sh"
