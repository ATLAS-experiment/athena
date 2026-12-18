#!/bin/bash
#
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#
# Launch both Athena jobs in the same MPI job for dynamic connections.

portfile="${PWD}/remote_exec_mpi_port.$$.txt"
log="${PWD}/remote_exec_mpi.log"
events=10

if test_remote_exec_run_server.py --transport=mpi --evtMax=1 >"${log}" 2>&1 ||
   ! grep -q "PortFile is required for MPI transport" "${log}"; then
  echo "FAIL: MPI server did not reject a missing PortFile"
  tail -50 "${log}"
  exit 1
fi

if test_remote_exec_run_server.py --transport=invalid --evtMax=1 >"${log}" 2>&1 ||
   ! grep -q "Unknown transport 'invalid'" "${log}"; then
  echo "FAIL: server did not reject an unknown transport"
  tail -50 "${log}"
  exit 1
fi

if test_remote_exec_run_client.py --transport=invalid --target=unused --evtMax=1 >"${log}" 2>&1 ||
   ! grep -q "Unknown transport 'invalid'" "${log}"; then
  echo "FAIL: client did not reject an unknown transport"
  tail -50 "${log}"
  exit 1
fi

"$1" "$2" 1 test_remote_exec_run_server.py \
  --transport=mpi --threads=2 --concurrent-events=2 \
  --port-file="${portfile}" --evtMax=${events} : \
  "$2" 1 test_remote_exec_run_client.py \
  --transport=mpi --target="${portfile}" --evtMax=${events} \
  >"${log}" 2>&1
status=$?

if [ "${status}" -ne 0 ]; then
  echo "FAIL: MPI Athena jobs exited with ${status}"
  tail -100 "${log}"
  exit 1
fi

if [ -e "${portfile}" ]; then
  echo "FAIL: MPI server did not remove its port file"
  exit 1
fi

if ! grep -q "Checked ${events} reply/replies" "${log}" ||
   ! grep -q "Request loop finished: ${events} request(s) accepted, ${events} event(s) run" "${log}"; then
  echo "FAIL: MPI Athena jobs did not process ${events} events"
  tail -100 "${log}"
  exit 1
fi

echo "test_remote_exec_mpi: all checks passed"
