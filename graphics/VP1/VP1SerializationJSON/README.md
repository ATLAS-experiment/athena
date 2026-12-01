# VP1SerializationJSON

`VP1SerializationJSON` converts VP1's current, filtered event view into JSON.
The name is intentionally client-neutral: the resulting event data may be
consumed by local or remote frontends.

For PRDs, `VP1PRDSystems` owns Athena retrieval and VP1 filtering. This package
accepts neutral snapshots containing stable StoreGate keys and PRD pointers,
and delegates conversion of individual Athena PRDs to
`JSONEventDataSerializer`. The current output fragment has the form:

```json
{
  "Hits": {
    "PixelClusters": [
      {"pos": [1.25, -2.5, 3.75], "id": "0x75bcd15"}
    ]
  }
}
```

Serialization is explicit. Merely loading VP1 or displaying PRDs does not
create JSON and does not enable any network transport.

## Network-facing messages

`serializePRDEvent` wraps the visible hit collections in an `eventData`
message. Run numbers, event numbers, and hit identifiers are strings so that
64-bit Athena values cross the JavaScript boundary without loss of precision.
`serializeEventMetadata` provides a compact `eventMetadata` message containing
the run number, event number, and UTC event timestamp. The timestamp is also
included in every `eventData` message.

`serializeAvailablePRDCollections` produces the collection-state message used
by the web interface. Each entry includes its StoreGate key, enabled/loaded
state, total loaded PRDs, and the number currently visible after VP1 cuts.

`serializePRDDetails` accepts a run number, event number, StoreGate collection
key, and hit identifier. It rejects stale-event and unknown-object requests
with structured errors and returns common PRD fields plus detector-specific
details for a matching hit. Pixel details currently include charge and ToT,
split information, cluster width, local position and covariance, collection
hash/index, and the RDO identifiers.

`VP1PrepRawDataSystem::jsonMessageReady` is the transport boundary. A future
WebSocket implementation can connect to this Qt signal. Calls to
`sendVisiblePRDJSON` and `sendPRDDetailsJSON` emit complete UTF-8 JSON messages
without coupling the PRD system to a particular network library.

The intended frontend request is:

```json
{
  "type": "getObjectDetails",
  "runNumber": "450000",
  "eventNumber": "1234567890123456789",
  "collection": "PixelClusters",
  "id": "0x208845066000000"
}
```

The transport parses those four identity fields and calls
`sendPRDDetailsJSON`. The response has type `objectDetails`, or type `error`
with a `staleEvent`, `collectionNotFound`, or `hitNotFound` code.

