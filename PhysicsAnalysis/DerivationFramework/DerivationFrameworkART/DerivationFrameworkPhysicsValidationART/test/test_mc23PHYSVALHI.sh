#!/bin/sh

# art-include: main/Athena
# art-description: DAOD building PHYSVALHI mc23
# art-type: grid
# art-memory: 4096
# art-input: /cvmfs/atlas-nightlies.cern.ch/repo/data/data-art/data_hi/mc23_5p36TeV.601589.PhPy8EG_A14_ttbar_hdamp258p75_nonallhadron.recon.AOD.e8599_s4576_s4483_r16930_skim.root
# art-input-nfiles: 1 
# art-output: *.pool.root
# art-output: checkFile*.txt
# art-output: checkxAOD*.txt
# art-output: checkIndexRefs*.txt

if [[ -z ${ArtInFile} ]]; then
    ArtInFile="/cvmfs/atlas-nightlies.cern.ch/repo/data/data-art/data_hi/mc23_5p36TeV.601589.PhPy8EG_A14_ttbar_hdamp258p75_nonallhadron.recon.AOD.e8599_s4576_s4483_r16930_skim.root"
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
