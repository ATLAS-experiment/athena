# VP1WebSocket

`VP1WebSocket` is a small, transport-only bridge for VP1 JSON messages. It
does not retrieve Athena data or know about PRDs. It broadcasts UTF-8 JSON
supplied by VP1, converts `getObjectDetails` messages into four string identity
fields, and forwards system-control requests. `VP1MainWindow` starts the server
with application lifetime, while channels attach their command handlers later.
Clients can therefore connect immediately after VP1 starts, and system or
channel replacement cannot close the listening socket.

The protocol is named `vp1-json`. Its current version, lifecycle, message
semantics, compatibility rules, and examples are defined in
[`PROTOCOL.md`](PROTOCOL.md). The normative JSON Schema for version 1 is
[`protocol/v1/vp1-json.schema.json`](protocol/v1/vp1-json.schema.json).
Every new connection receives a `serverHello` message advertising the selected
protocol version and server capabilities before the initial state snapshots.

When a browser connects, VP1 sends the current `eventMetadata`, an
`availableSystems` list, and the available PRD collection state. Event metadata
comes from the main window, so it is available even while Hits is disabled. New
metadata is also broadcast whenever VP1 loads another event. A client can use
`setSystemEnabled` with the channel name, system name, and requested state; VP1
responds with `systemState` and an updated systems list. Every system entry has
a `jsonSupported` capability flag. It is `false` by default and a system must
explicitly opt into the JSON interface; clients should display unsupported
systems for discovery but must not offer controls for them. Enabling Hits starts
PRD collection discovery and event-data messages. A client can toggle a listed
native Hits collection with `setPRDCollectionEnabled`; VP1 responds with
`prdCollectionState` and broadcasts the updated collection and visible-hit
data.

The server binds only to `127.0.0.1`. When VP1 runs remotely, expose it to the
client browser with SSH local port forwarding rather than opening a public
listening socket.

`web/vp1-json-client.html` is a dependency-free diagnostic client. It renders
the available VP1 systems as synchronized checkboxes, renders the current hit
list, displays raw messages, and sends a detail request when a hit is clicked.
It is a protocol prototype for testing JSON clients.

`web/vp1-threejs-client.html` is a minimal Three.js rendering proof of concept.
It enables the JSON-capable Hits system, lets the user select PRD collections,
and draws every visible hit as a box. It uses one `InstancedMesh` per collection
to keep the draw-call count low and reports the box count, draw calls, rebuild
time, and frame rate. The current view can be exported as an HD, 4K, or 8K PNG,
subject to the browser and GPU maximum render size. A toggleable red 16:9 frame
previews the exact crop used by the three visible-view exports and dims the area
outside it. Visible-view exports capture the frame when shown or the complete
browser viewport otherwise. For a non-16:9 browser view, HD/4K/8K defines the
output height and the width follows the live viewport aspect ratio, avoiding
both padding and distortion. A separate HD/4K/8K row renders the full 16:9
camera scene directly at the requested resolution. The page loads a pinned
Three.js release from jsDelivr, so the browser needs network access to the CDN.

The `JSONWebSocketServer*` tests separately cover connection and broadcast,
generic system commands, PRD collection commands, PRD detail requests,
malformed requests, and reuse of the application-lifetime server. The protocol
tests use a real Qt WebSocket client and an ephemeral loopback port.


## WebSocket prototype

Use `--server` to start VP1 without showing its native GUI and wait for JSON
WebSocket connections and commands:

```bash
vp1 --server /path/to/ESD.pool.root
```

The loopback-only server listens on port 8765 by default. Select another port
with `--server-port`:

```bash
vp1 --server --server-port 9876 /path/to/ESD.pool.root
```

Server mode loads the `3DCocktail` plugin and channel by default, so the Hits
system can be enabled immediately by a client. Select another discoverable
plugin or channel at startup with:

```bash
vp1 --server --server-plugin Geometry /path/to/ESD.pool.root
```

Plugin names are matched case-insensitively against the library filename, its
name without `lib` and `Plugin`, and its advertised channel name. If the
selector names a plugin with several channels, its first advertised channel is
used. List the plugin libraries visible through the current Athena environment
without starting event processing with:

```bash
vp1 --server-list-plugins
```

The `eventMetadata` message reports the selected server `plugin` and `channel`.
The diagnostic web client displays them with the run, event, and timestamp so
the active server configuration remains visible after reconnecting.

Server mode keeps VP1's normal event-processing and Qt event loop active, but
does not show the main window and does not perform the snapshot-and-exit actions
of batch mode. VP1 messages, including connections and commands, are written to
the terminal. `--server` and `--batch` are mutually exclusive.

For development and compatibility, setting `VP1_JSON_WEBSOCKET=1` still enables
the transport in the regular GUI. Its port can be overridden with
`VP1_JSON_WEBSOCKET_PORT`. The server broadcasts updated event data after VP1
collection/cut changes. It accepts `getObjectDetails` requests,
`setSystemEnabled` commands, and `setPRDCollectionEnabled` commands.

Open `VP1WebSocket/web/vp1-json-client.html` on the client machine and connect
to `ws://localhost:8765`. The page shows the raw messages and makes a detail
request when a displayed hit is clicked.

For the rendering performance proof of concept, open
`VP1WebSocket/web/vp1-threejs-client.html`, connect to the same URL, and enable
one or more PRD collections. The camera automatically frames the first event;
drag to orbit, scroll to zoom, and right-drag to pan.

### Testing VP1 remotely on lxplus

The server deliberately listens only on the remote machine's loopback
interface. Use SSH local port forwarding to make that socket available to a
browser on the client machine without exposing an unauthenticated port on the
CERN network.

1. On the client machine, open the lxplus SSH session and create the tunnel:

   ```bash
   ssh -Y \
     -o ExitOnForwardFailure=yes \
     -L 8765:127.0.0.1:8765 \
     USER@lxplus.cern.ch
   ```

   `-Y` supplies the X display still required by the current Qt/SoQt stack,
   even though server mode does not show the native main window. It can be
   omitted if the session provides a display by another mechanism. Keep this
   SSH connection open throughout the test.

2. In that same lxplus session, set up Athena and the local build, then start
   VP1 in server mode:

   ```bash
   vp1 --server --server-port 8765 /path/to/ESD.pool.root
   ```

3. On the client machine, open
   `VP1WebSocket/web/vp1-json-client.html`, leave its WebSocket address as
   `ws://localhost:8765`, and click **Connect**.

The resulting connection is:

```text
local browser -> localhost:8765 -> SSH tunnel
              -> lxplus 127.0.0.1:8765 -> VP1
```

VP1 should report both that server mode is listening on port 8765 and that a
WebSocket client has connected.

If port 8765 is already occupied on the client machine, choose a different
local port while leaving the remote VP1 port unchanged:

```bash
ssh -Y \
  -o ExitOnForwardFailure=yes \
  -L 9876:127.0.0.1:8765 \
  USER@lxplus.cern.ch
```

Then connect the page to `ws://localhost:9876`.

The `lxplus.cern.ch` alias may select a different login node for each new SSH
connection. Run VP1 through the SSH connection that owns the tunnel. The
selected node can be checked after login with:

```bash
hostname -f
```

For manual inspection, `VP1PRDSystems` can print the filtered PRD JSON whenever
a collection is enabled or disabled and whenever a VP1 cut changes the visible
PRDs. Enable this opt-in diagnostic before launching VP1:

```bash
export VP1_PRINT_JSON=1
```


