# DumpEventDataToJSON

`DumpEventDataToJSON` is the Athena-facing JSON dumper. It configures and runs
`DumpEventDataToJsonAlg`, retrieves event objects through StoreGate, and writes
complete event JSON documents.

PRD-to-JSON conversion has been moved to the reusable
`JSONEventDataSerializer` package. The dumper retains all Athena-specific
work: selecting StoreGate keys, reading PRD containers, flattening their
collections, preserving the existing empty-container behavior, and placing
the serialized arrays under the appropriate `Hits` collection names.

The dependency direction is therefore:

```text
DumpEventDataToJSON
  -> retrieves Athena PRD containers
  -> calls JSONEventDataSerializer
  -> assembles and writes the event document
```

This boundary allows VP1 and other Athena clients to apply their own
selection and filtering before using the same PRD translator. The serializer
does not access StoreGate and does not write files.

## Tests

### PRD regression test

`DumpEventDataToJSONPRDRegression_test` constructs a Pixel PRD and compares
the outsourced serializer result with the JSON object produced by the former
inline conversion. This protects the existing `pos` and `id` schema and
numeric values.

Run it with:

```bash
ctest --test-dir build --output-on-failure \
  -R DumpEventDataToJSONPRDRegression
```

### Real-ESD integration test

`DumpEventDataToJSONPRDIntegration_test` is optional because it requires a
local ESD file containing PRD collections. Enable it while configuring the
WorkDir:

```bash
cmake -S athena/Projects/WorkDir -B build \
  -DDUMP_EVENT_DATA_TO_JSON_TEST_FILE=/absolute/path/to/ESD.pool.root
cmake --build build
```

Then run:

```bash
ctest --test-dir build --output-on-failure \
  -R DumpEventDataToJSONPRDIntegration
```

The test launches the normal `DumpEventDataToJSONConfig` Athena job for one
event. `DumpEventDataToJsonAlg` reads the PRDs and writes `EventData.json`; a
separate validator then requires non-empty `PixelClusters` and `SCT_Clusters`
arrays and checks every hit's `pos` and `id` fields.

The integration test passes `--noExtrap` because track extrapolation is not
part of PRD serialization and can introduce unrelated floating-point warnings.
The regular dumper continues to enable extrapolation by default.

Run all tests registered by these packages with:

```bash
ctest --test-dir build --output-on-failure
```

