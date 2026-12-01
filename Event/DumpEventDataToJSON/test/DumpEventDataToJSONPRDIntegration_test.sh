#!/usr/bin/env bash
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

set -euo pipefail

input_file=$1
validator=$2
output_file=EventData.json

python -m DumpEventDataToJSON.DumpEventDataToJSONConfig \
  --filesInput "${input_file}" \
  --evtMax 1 \
  --noExtrap \
  --output "${output_file}"

python "${validator}" "${output_file}"
