#!/bin/bash
#
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Run the ITk GPU tracking split over gRPC: the client sends the pixel
# bytestream and the strip cells, the server runs the GPU part of the pipeline
# given as the first argument (g080, g180 or g230), and the client finishes the
# reconstruction up to the xAOD TrackParticles.

pipeline="${1:-g180}"
events="${2:-3}"

portfile="${PWD}/remote_exec_itk_split_${pipeline}_port.txt"
serverlog="${PWD}/remote_exec_itk_split_${pipeline}_server.log"
clientlog="${PWD}/remote_exec_itk_split_${pipeline}_client.log"
rm -f "${portfile}"

remote_exec_itk_split.py --role=server --pipeline="${pipeline}" \
  --threads=2 --concurrent-events=2 \
  --port=0 --port-file="${portfile}" --evtMax=${events} \
  >"${serverlog}" 2>&1 &
serverpid=$!

cleanup() {
  if kill -0 ${serverpid} 2>/dev/null; then
    echo "server still running, killing it"
    kill -TERM ${serverpid} 2>/dev/null
    sleep 2
    kill -KILL ${serverpid} 2>/dev/null
  fi
}
trap cleanup EXIT

remote_exec_itk_split.py --role=client --pipeline="${pipeline}" \
  --threads=2 --concurrent-events=2 \
  --evtMax=${events} --target="${portfile}" \
  >"${clientlog}" 2>&1
clientrc=$?

if [ ${clientrc} -ne 0 ]; then
  echo "FAIL: the client job exited with ${clientrc}"
  tail -80 "${clientlog}"
  echo "--- server ---"
  tail -40 "${serverlog}"
  exit 1
fi

# The server must come down on its own after serving the requested events
serverrc=1
for _ in $(seq 1 60); do
  if ! kill -0 ${serverpid} 2>/dev/null; then
    wait ${serverpid}
    serverrc=$?
    break
  fi
  sleep 1
done

if [ ${serverrc} -ne 0 ]; then
  echo "FAIL: the server did not stop cleanly (${serverrc}); server log:"
  tail -80 "${serverlog}"
  exit 1
fi

if ! grep -q "Request loop finished: ${events} request(s) accepted, ${events} event(s) run" "${serverlog}"; then
  echo "FAIL: the server did not run ${events} events; server log:"
  tail -40 "${serverlog}"
  exit 1
fi

for log in "${clientlog}" "${serverlog}"; do
  if ! ATLAS_CTEST_TESTNAME="$(basename "${log}" .log)" \
       ATLAS_CTEST_TESTSTATUS=0 ATLAS_CTEST_LOG_IGNORE_PATTERN="ERROR Locating dev file .*\. Do not let this propagate to a release!" noerror.sh; then
    exit 1
  fi
done

echo "test_remote_exec_itk_split ${pipeline}: all checks passed"
exit 0
