# JSONEventDataSerializer

`JSONEventDataSerializer` converts Athena event-data objects into a reusable
JSON representation for web and other clients. It deliberately has no
StoreGate, algorithm, file-output, VP1, or transport responsibilities. Callers
retrieve and filter Athena objects before passing non-owning pointers to this
package.

## PRD serialization

The public API is declared in
`JSONEventDataSerializer/PRDSerializer.h`:

```cpp
nlohmann::json JSON::serializePRD(const Trk::PrepRawData& prd);

nlohmann::json JSON::serializePRDs(
    const std::vector<const Trk::PrepRawData*>& prds);
```

Each PRD is represented as a JSON hit:

```json
{
  "pos": [1.25, -2.5, 3.75],
  "id": 123456789
}
```

The list overload returns a JSON array and skips null pointers. It preserves
the input order. An empty list produces an empty array.

`serializePRDDetails` provides structured, on-demand information for one PRD.
It includes common identifier, position, covariance, collection index, and RDO
fields. Pixel clusters additionally expose their charge/ToT, split state,
omega values, ganged state, and cluster width. Identifiers in this detailed
browser-facing representation are hexadecimal strings to preserve all 64 bits
when consumed by JavaScript.

The serializer supports Pixel and SCT silicon clusters, TRT drift circles,
MDT, CSC strip and CSC clusters, MM, RPC, TGC, and sTGC PRDs. Unsupported PRD
types raise `std::invalid_argument` and identify the missing concrete type.

Concrete PRD dispatch is intentional. Calling the concrete `globalPosition()`
implementation preserves detector-specific behavior, including the MDT
position semantics used by the previous `DumpEventDataToJSON` conversion.

## Unit test

`PRDSerializer_test` constructs PRDs with known identifiers and positions and
checks single-object, list, null-pointer, empty-list, and Pixel detail
serialization.

After building a WorkDir, run it with:

```bash
ctest --test-dir build --output-on-failure \
  -R JSONEventDataSerializer_PRDSerializer
```

