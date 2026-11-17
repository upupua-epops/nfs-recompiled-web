# NET-4A — Isolated three-endpoint virtual TCP transport

## Result and acceptance boundary

Base: published `port-web`, `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`.
Read [NET-4](net4-multiplayer-topology-audit.md) for the independently verified
native Client-Server path and two-machine VM-policy restrictions.

An explicit **three-endpoint relay profile** now supports one HOST and two
CLIENT transports. The default profile remains two endpoints. The virtual
Winsock adapter required **no production changes**: its existing per-stream
maps, accepted queues, guest handles and select paths pass the three-guest test.
No new endpoint is represented by a fabricated EA machine/player record.

Validation crosses three independent Node/WASM processes, real stdcall Winsock
adapters and a real local WebSocket relay. It establishes transport correctness
for the tested cases. It does **not** establish three-Safari behavior, a native
three-machine lobby, original EA negotiation with three machines, race startup
or race simulation. The EA callback/barrier/state path is not executed by the
new transport harness and no original packet or ACK is manufactured.

## Minimal functional change

`experiments/net1/relay.cjs::createRelay` gains `maxEndpoints`, default2. Only
explicit values2/3 are accepted; this increment does not advertise8 endpoints.

| Area | Historical/default2 | Explicit NET-4A3 |
| --- | --- | --- |
|WebSocket admission |At most2 connections |At most3; fourth receives HTTP503 |
|Automatic addresses |10.0.0.3/10.0.0.4 |10.0.0.3/10.0.0.4/10.0.0.5, unique among live endpoints |
|Role ownership |One HOST and one CLIENT |One HOST and multiple CLIENT endpoints; endpoint records retain their individual role. CLIENT is not a singleton map entry. |
|Diagnostic overrides |Fixed HOST10.0.0.1 / fixed CLIENT10.0.0.2 |HOST override keeps10.0.0.1. First explicit CLIENT can keep10.0.0.2; further explicit CLIENTS use an available neutral-pool address. No duplicate address is assigned. |
|HOST routing |10.0.0.1 resolves to the actual current HOST |Same alias, independent of endpoint registration order and the HOST's real virtual address |

Role confirmation serials, active-link role-change rejection, per-endpoint
listeners, accepted stream IDs, DATA/CREDIT/FIN/CLOSE/RESET semantics, seven-link
limit,64KiB credit,16KiB chunks and128KiB WebSocket-output guard remain unchanged.
Payloads are opaque; no message is broadcast merely because it belongs to a
CLIENT. Explicit directed connections preserve the original endpoint identities.
The existing automatic CLIENT→HOST restriction is retained. Diagnostic overrides
retain their prior routing semantics; they are not a new peer-mesh feature.

The helper retains the existing role map for unique role ownership. In the
three-endpoint profile only HOST is singleton; all CLIENT identities stay in
the existing endpoint set and individual stream/link maps. Disconnecting one
CLIENT cannot delete another CLIENT's role or the HOST alias. Addresses are
stable for a live WebSocket and available for reuse after its disconnection;
rejoining receives new virtual stream IDs rather than inheriting an old stream.

`experiments/net4a/relay.cjs` is a separate opt-in entry point, port8004:

```sh
node experiments/net4a/relay.cjs
```

It preserves the production Origin allowlist (`http://127.0.0.1:8001`) and only
binds loopback. The existing8002/8003 relay processes are not restarted or
replaced. This command is supplied for future isolated integration; no persistent
8004 service is started during this task.

## Actual adapter/ABI test path

New test-only files:

* `experiments/net4a/CMakeLists.txt`: separate Node/WASM target using the existing
  unchanged core archive. No game translation or stable output is regenerated.
* `tests/net4a_transport.cpp`: real WinApplication/guest thread and installed
  Winsock wrappers. Test commands call socket/bind/listen/connect/accept,
  send/recv/peek/select, ioctlsocket, getsockname, shutdown and closesocket.
* `scripts/run-net4a-transport.cjs`: three isolated guests and an ephemeral real
  relay. HOST is opened last, so registration order cannot imply role.
* `tests/net4a_relay.cjs`: explicit capacity and Origin-policy regressions.

The harness supplies transport-role requests directly to the existing role
adapter; it does not replay native Create/Join or publish EA role/session state.
Explicit HELLO overrides and ROLE/ROLE_READY responses come from the real relay.
The role-changing code is not replaced by successful doubles.

A test bridge passes actual serialized relay envelopes into the adapter and
forwards its outgoing envelopes over Node's standard WebSocket. It replaces
only the browser-specific send plumbing inside the harness. `net1::install`
initially installs its browser sender; the harness must bind its own bridge
**after** that call. The initial test exposed this harness setup mistake, which
was fixed without changing the production adapter. Earlier failed test evidence
is retained. No failure was bypassed with a fabricated response.

The three guests each own their own memory, handles, queues, guest thread and
FIFO VM. Test-command dispatch releases its VM while awaiting a host test
command; blocking socket/role operations use the adapter's existing release and
FIFO readmission. This is not a new game scheduler/admission policy. No barrier
function executes, and no fake guest return address is installed.

Opaque test payloads are labeled NET4A byte patterns and a bounded full-window
pattern, **not EA protocol messages**. Exact ordered-byte comparisons, not
simulated native participants, determine success. Normal guest teardown asserts
that its stream map is empty and native EA phase/machine count/HOST word and
native clock remain zero. Calls verify the existing stdcall stack cleanup and
preserved-register contract. Abruptly killed test processes deliberately do not
claim graceful resource teardown; their peer reset/rejoin paths are checked.

## Reproducible checks and results

Ignored evidence: `local/net4a-review-v1/`. Test logs are not staged/versioned.
Build: `build/net4a-transport-v1/net4a_transport.js`.

With the repository SDK environment and writable repository-local Emscripten
caches selected:

```sh
emcmake cmake -S experiments/net4a -B build/net4a-transport-v1 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DNET4A_CORE="$PWD/build/web-net3a-v1/libnfs_core.a"
cmake --build build/net4a-transport-v1 -j 3
node scripts/run-net4a-transport.cjs build/net4a-transport-v1/net4a_transport.js local/net4a-new-results 5
node tests/net4a_relay.cjs
node tests/net1_relay.cjs
node tests/net3_role_relay.cjs
```

The runner refuses an existing output directory to preserve evidence. Its
processes, ports and timeouts belong only to the technical test; none are native
EA timing changes. Node sends no Origin, so its **ephemeral test relay only**
explicitly permits that missing header, as the existing paired harness does.
The separate capacity suite exercises the unchanged real browser-Origin policy.

| Check | Result / scope |
| --- | --- |
|Three-guest runs |15/15 complete scenarios:5 repetitions each of all-automatic, fixed HOST/mixed CLIENTS and two explicit CLIENT overrides.75 WASM process instances including intentional CLIENT/HOST replacement; not75 concurrent players. |
|Registration / roles |Three distinct live addresses; two CLIENTS can coexist; HOST opened last; missing HOST and duplicate HOST reject with original transport errors; automatic client-to-client connection rejects; live-stream role change rejects. |
|Capacity / isolation |Default2 still accepts only2; NET-4A3 accepts3 and returns HTTP503 to the fourth. Wrong Origin remains403. Capacities outside2/3 are rejected. |
|Bidirectional streams |Both CLIENTS connect to one listener, with independent accepted handles and the right peer address/port. Overlapping client-local IDs do not mix flows. Concurrent readiness, ordered exact bytes, partial reads and MSG_PEEK pass. |
|Credit |One stream fills its64KiB send window and returns WSAEWOULDBLOCK in nonblocking mode. The other stream still transfers. Consumer removal returns credit, and the saturated stream successfully sends again. No window or output-buffer limit is enlarged. |
|Disconnect / rejoin |Abrupt CLIENT1 loss resets only its HOST stream; CLIENT2 keeps transferring. CLIENT1 rejoins. HOST loss resets both live client streams; a new HOST claims the alias, listens and accepts both again. Graceful half-close retains buffered bytes, EOF and reverse-direction traffic. Remaining streams are independent. |
|Historical relay / roles |Legacy NET-1 and NET-3 automatic/mixed-override suites pass with default2 **and** explicit3. Transport framing, segmentation, credits, FIN, reset, retry and role-swap regressions retained. |
|Original EA regression harnesses |320 NET-2H/I/J/K/L/M/R/S pairs /1,680 original barrier completions and callbacks pass through the relay with its unchanged default2 profile.40 NET-3A automatic-role Quit32/Finish7 pairs also pass. This is original two-machine coverage, not EA three-machine coverage. |
|Shared regressions |76 Python checks,17 existing CPU/WASM probes and8 JavaScript suites pass, covering native ABI, address/connect, lobby/transition, VM/FIFO, pause, threads/TLS/graphics ownership, ranges, config/video/Fog/textures/defaults, persistence and log download. |
|Compilation |New standalone transport WASM compiles/links. The existing game build reports `ninja: no work to do`; its served artifacts are not replaced. |
|GPU |Existing isolated Safari contracts/THRASH driver/fixture/pattern/video-mode probes pass;29 THRASH RGBA sample records match the NET-3A reference exactly. Includes alpha/depth, formats, Fog, lines, LFB/finish and640/720/1080 mode transitions. This is not a three-Safari game or full-frame/Windows-parity validation. |

The definitive repeated transport evidence is `validated-runs-v3/results.json`;
wire-event summaries and bounded per-process logs are adjacent. First development
runs are retained separately and not counted as additional accepted coverage.

## Preview decision and next boundary

No new playable preview is generated: the current game still points to the
validated8003 relay and its VM policy still requires exactly two machines.
Redirecting it to8004 or showing three synthetic lobby players would not close
NET-4A's transport acceptance and would confuse later native validation. Existing
preview URLs, MEMFS settings and persistent/stable profiles remain untouched.

The separate8004 entry point is ready for a future explicitly configured
experimental game profile; it is not secretly enabled by a stable launcher.
**No three-browser Safari transport/lobby/race test is claimed here.** The only
Safari execution in this task is the existing independent GPU probe.

Next bounded NET-4B work: opt-in relay endpoint configuration for a separate
MEMFS profile, then actual original Create/Join with three machines and evidence
of machine indices, names, options and native callbacks. The known common VM
policy constraints remain unchanged: machine count2, indexed argument<2 and
HOST peer-wait index1. Any admission extension needs its own audited multi-peer
harness and authorization before progressing toward NET-4C race startup.

Risks still open: three-machine native lobby/protocol scheduling; shared HOST
WebSocket backpressure across several streams; native departed-slot reuse;
multiple outstanding join/leave transitions; browser resource load and race
synchronization/performance. Fifteen controlled transport runs do not validate
all transport interleavings or eight-player operation. No evidence justifies
changing the credit window, relay output guard, native backlog, physics, clocks,
VM FIFO, graphics or original EA messages.

## Files and preservation

The only pre-existing file modified is `experiments/net1/relay.cjs`. Added files
are the separate relay entry point/CMake target, harness/runner/capacity tests
listed above, and this report. Production Winsock, VM/barrier policy, lobby,
callbacks, native executable, graphics, physics/timing and persistence sources
match the starting snapshot. The earlier NET-4 audit remains unchanged.

All99 protected artifact fingerprints plus5 accepted NET-3A preview artifacts
are checked unchanged. The8 unrelated headless/space-review files retain their
hashes. No real IndexedDB database or saved-game data is opened, imported,
modified or used by these tests. HEAD remains`2aebc321`; no staged changes,
cleanup, commit or push.
