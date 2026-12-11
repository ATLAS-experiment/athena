#!/bin/bash
# art-description: Run-4 RDO to NTUP_PHYSVAL and output plots via dcube, on Run4  single lep ttbar
# art-type: grid
# art-memory: 6144
# art-include: main/Athena
# art-input: group.perf-tau.mc23_valid.801002.Py8EG_A14NNPDF23LO_Gammatautau_MassWeight.recon.RDO.e8514_e8586_s4680_r17880
# art-input-nfiles: 2
# art-output: *.root
# art-output: *.xml
# art-output: dcube*
# art-html: dcube_wrt_last_nightly
# art-athena-mt: 8

run () {
  name="${1}"
  cmd="${@:2}"
  echo "Running transform for ${name}\n"
  time ${cmd}
  rc=$?
  echo "art-result: $rc ${name}"
  return $rc
}

checkstep () {
  if [ $? != 0 ]
  then
    exit $?
  else
    echo "${1} Succeeded"
  fi
}

file=test_TAU_PhysVal_run4.sh
script="`basename \"$0\"`"
number_of_events=1000

#References for producing the output dcube pages
lastref_dir=last_results
dcube_xml="${Athena_DIR}/src/PhysicsAnalysis/TauID/TauDQA/config/dcube_config_TAU.xml"

echo "Executing script ${file}"
echo " "
"$file" ${number_of_events}

echo "Download results from previous nightly"
art.py download --user=artprod --dst="$lastref_dir" "$ArtPackage" "$ArtJobName"
ls -la "$lastref_dir"

run "DCUBE_LAST" \
  $ATLAS_LOCAL_ROOT/dcube/current/DCubeClient/python/dcube.py \
  -p -x dcube_wrt_last_nightly \
  -c ${dcube_xml} \
  -r ${lastref_dir}/NTUP_MERGE_PHYSVAL.root \
  NTUP_MERGE_PHYSVAL.root

checkstep "DCUBECREATION"
exit "Everything done $?"

