#!/bin/sh

# art-include: main/Athena
# art-description: DAOD building PHYSVALHI data23
# art-type: grid
# art-memory: 4096
# art-input: /cvmfs/atlas-nightlies.cern.ch/repo/data/data-art/data_hi/data23_hi.00463364.physics_HardProbes.AOD.r16069_p6447_skim
# art-input-nfiles: 1 
# art-output: *.pool.root
# art-output: checkFile*.txt
# art-output: checkxAOD*.txt
# art-output: checkIndexRefs*.txt

if [[ -z ${ArtInFile} ]]; then
    ArtInFile="/cvmfs/atlas-nightlies.cern.ch/repo/data/data-art/data_hi/data23_hi.00463364.physics_HardProbes.AOD.r16069_p6447_skim"
fi

set -e

Derivation_tf.py \
--inputAODFile ${ArtInFile} \
--outputDAODFile art.pool.root \
--formats PHYSVALHI \
--maxEvents -1 \

echo "art-result: $? reco"

checkFile.py DAOD_PHYSVALHI.art.pool.root > checkFile_PHYSVALHI.txt

echo "art-result: $?  checkfile"

checkxAOD.py DAOD_PHYSVALHI.art.pool.root > checkxAOD_PHYSVALHI.txt

echo "art-result: $?  checkxAOD"

checkIndexRefs.py DAOD_PHYSVALHI.art.pool.root > checkIndexRefs_PHYSVALHI.txt 2>&1

echo "art-result: $?  checkIndexRefs"
