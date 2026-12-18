#!/bin/bash
#
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Run the codec client and server as ranks in the same MPI job.

codec="$3"
events=5
input=()
case "${codec}" in
  ByteStream|ByteStreamSelection)
    sample=RAW_RUN3
    expected="reply/replies"
    ;;
  RootObject)
    sample=""
    expected="histogram(s)"
    ;;
  xAODTracks)
    sample=AOD_RUN3_DATA
    expected="container(s)"
    ;;
  LArRawChannels)
    sample=RDO_RUN3
    expected="LArRawChannels container(s)"
    ;;
  *)
    echo "FAIL: unknown codec configuration '${codec}'"
    exit 1
    ;;
esac

if [ -n "${sample}" ]; then
  inputfile="$(python -c 'import sys; from AthenaConfiguration.TestDefaults import defaultTestFiles as d; print(getattr(d, sys.argv[1])[0])' "${sample}")" || exit 1
  input=("--filesInput=${inputfile}")
fi

portfile="${PWD}/remote_exec_mpi_${codec}_port.$$.txt"
log="${PWD}/remote_exec_mpi_${codec}.log"
export REMOTE_TIMEOUT="${REMOTE_TIMEOUT:-560}"

"$1" "$2" 1 test_remote_exec_run_codecs_server.py \
  --transport=mpi --threads=2 --concurrent-events=2 \
  --port-file="${portfile}" --evtMax="${events}" : \
  "$2" 1 test_remote_exec_run_codecs_client.py \
  --transport=mpi --target="${portfile}" --client-cfg "${codec}ClientCfg" \
  --evtMax="${events}" "${input[@]}" >"${log}" 2>&1
status=$?

if [ "${status}" -ne 0 ]; then
  echo "FAIL: MPI ${codec} jobs exited with ${status}"
  tail -100 "${log}"
  exit 1
fi

if [ -e "${portfile}" ]; then
  echo "FAIL: MPI server did not remove its port file"
  exit 1
fi

if ! grep -Fq "Checked ${events} ${expected}" "${log}" ||
   ! grep -Fq "Request loop finished: ${events} request(s) accepted, ${events} event(s) run" "${log}"; then
  echo "FAIL: MPI ${codec} jobs did not verify ${events} events"
  tail -100 "${log}"
  exit 1
fi

ATLAS_CTEST_TESTNAME="$(basename "${log}" .log)" \
  ATLAS_CTEST_TESTSTATUS=0 noerror.sh || exit 1

echo "test_remote_exec_codecs_mpi: ${codec} checks passed"
