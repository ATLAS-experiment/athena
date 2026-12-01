# VP1 JSON WebSocket protocol

This document defines version 1 of the client-neutral JSON protocol exposed by
VP1. The normative machine-readable definition is
[`protocol/v1/vp1-json.schema.json`](protocol/v1/vp1-json.schema.json), using
JSON Schema draft 2020-12.

## Transport and versioning

- Each protocol message is one UTF-8 JSON object in one WebSocket text frame.
- VP1 listens on loopback only. Remote clients connect through an SSH tunnel.
- The protocol name is `vp1-json` and the current major version is `1`.
- Immediately after accepting a connection, the server sends `serverHello` to
  that client. The selected version applies to subsequent messages on the
  connection.
- Clients must reject an unsupported `protocolVersion`. They should use the
  advertised `capabilities` rather than infer features from the version.
- Clients must ignore unknown object properties and unknown server message
  types for forward compatibility. Version 1 implementations currently emit
  only properties defined by the schema.

Example handshake:

```json
{
  "type": "serverHello",
  "protocol": "vp1-json",
  "protocolVersion": 1,
  "supportedProtocolVersions": [1],
  "capabilities": [
    "eventMetadata",
    "systemDiscovery",
    "systemControl",
    "prdCollectionDiscovery",
    "prdCollectionControl",
    "eventData",
    "objectDetails"
  ]
}
```

The handshake is additive and backward-compatible: older clients that ignore
unknown message types continue to receive the existing state messages.

## Representation rules

- `runNumber`, `eventNumber`, timestamps in integer form, and hit identifiers
  are strings. This prevents loss of 64-bit values in JavaScript.
- Hit identifiers use hexadecimal strings such as `0x208845066000000`.
- `timestamp` is an ISO 8601 UTC string. `timestampSeconds` and
  `timestampNanoseconds` preserve the corresponding EventInfo integer fields.
- Positions are `[x, y, z]` arrays in the Athena/VP1 length unit (millimetres).
- Collection names are StoreGate keys and are event-scoped.
- A hit identity is the tuple `(runNumber, eventNumber, collection, id)`.

## Connection and state flow

A typical client observes and performs the following sequence:

1. Server sends `serverHello`.
2. Server sends `eventMetadata` and `availableSystems`.
3. Client sends `setSystemEnabled` for a system whose `jsonSupported` and
   `switchable` fields are both true.
4. Server responds with `systemState`, then publishes `availableSystems`.
5. The enabled Hits system publishes `availableCollections`.
6. Client sends `setPRDCollectionEnabled`.
7. Server responds with `prdCollectionState` and publishes updated
   `availableCollections` and `eventData` snapshots.
8. Client may send `getObjectDetails` for a hit in the current snapshot.
9. Server responds with `objectDetails` or `error`.

State messages are snapshots, not patches. Clients should replace the previous
state of the same kind. Messages are broadcast to all connected clients except
`serverHello`, which is sent only to the newly connected client.

There are currently no request identifiers. Command acknowledgements are
correlated by their channel/system or collection fields. Clients should avoid
sending multiple concurrent commands for the same target.

## Server messages

### `eventMetadata`

Identifies the event loaded by VP1. `plugin` and `channel` are present when VP1
was started in server mode with a selected plugin.

```json
{
  "type": "eventMetadata",
  "runNumber": "501885",
  "eventNumber": "45047960",
  "timestamp": "2025-07-06T03:25:51Z",
  "timestampSeconds": "1751772351",
  "timestampNanoseconds": "0",
  "plugin": "libVP13DCocktailPlugin.so",
  "channel": "3DCocktail"
}
```

### `availableSystems`

Lists systems provided by loaded channels. `jsonSupported` states whether the
system implements this JSON interface. A client must not offer remote controls
for a system where it is false.

```json
{
  "type": "availableSystems",
  "systems": [{
    "channel": "3DCocktail",
    "name": "Hits",
    "enabled": false,
    "switchable": true,
    "jsonSupported": true
  }]
}
```

### `systemState`

Acknowledges `setSystemEnabled`. `accepted` reports whether VP1 found and
controlled the requested system. `enabled` is true only when enabling was
requested and accepted; clients should use the following `availableSystems`
snapshot as the authoritative state.

### `availableCollections`

Lists PRD collections for the current event. `totalHits` is the collection
size, while `visibleHits` is the count remaining after current VP1 cuts.

```json
{
  "type": "availableCollections",
  "runNumber": "501885",
  "eventNumber": "45047960",
  "collections": [{
    "key": "PixelClusters",
    "enabled": true,
    "loaded": true,
    "totalHits": 5836,
    "visibleHits": 3790
  }]
}
```

### `prdCollectionState`

Acknowledges `setPRDCollectionEnabled`. The subsequent
`availableCollections` snapshot is authoritative.

### `eventData`

Contains the current event identity and all currently visible hits grouped by
collection. A new snapshot replaces the previous hit data.

```json
{
  "type": "eventData",
  "runNumber": "501885",
  "eventNumber": "45047960",
  "timestamp": "2025-07-06T03:25:51Z",
  "timestampSeconds": "1751772351",
  "timestampNanoseconds": "183259295",
  "Hits": {
    "PixelClusters": [{
      "id": "0x208845066000000",
      "pos": [-19.8368, -30.3378, 260.682]
    }]
  }
}
```

### `objectDetails`

Returns structured details for one visible PRD. `details` always contains the
common PRD fields and may contain type-specific objects such as `pixel`.

### `error`

Reports a failed detail lookup or serialization. Current detail error codes are
`staleEvent`, `collectionNotFound`, and `hitNotFound`; serialization uses
`serializationFailed`. Clients must tolerate additional codes.

## Client commands

### `setSystemEnabled`

```json
{
  "type": "setSystemEnabled",
  "channel": "3DCocktail",
  "system": "Hits",
  "enabled": true
}
```

### `setPRDCollectionEnabled`

```json
{
  "type": "setPRDCollectionEnabled",
  "collection": "PixelClusters",
  "enabled": true
}
```

### `getObjectDetails`

```json
{
  "type": "getObjectDetails",
  "runNumber": "501885",
  "eventNumber": "45047960",
  "collection": "PixelClusters",
  "id": "0x208845066000000"
}
```

The event identity prevents a delayed selection from resolving against a newer
event.

## Invalid requests

The current transport validates command structure and emits an internal
`malformedRequest` Qt signal for invalid JSON, missing fields, wrong field
types, or unknown commands. It does not yet return a protocol error message to
the requesting client. Adding client-visible request errors and request IDs is
reserved for a future compatible extension or protocol version.

## Evolution rules

- New optional fields, message types, capabilities, and error codes may be
  added without changing the major version.
- Removing or renaming fields, changing field types or units, or changing
  command semantics requires a new major protocol version.
- Schemas for published major versions remain under `protocol/vN/`.
