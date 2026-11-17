# NET-4E6A — Relay Ready bootstrap audit

## Decision

**The original failure is confirmed; its root cause is not demonstrated.**
The missing boundary is between a real JavaScript-observed WebSocket message
and its acceptance/publication by the C++ transport. No readiness correction,
callback reorder, replay, retry or scheduling change is applied. **NET-4E6
remains unpublished.** A single instrumented execution of the affected legacy
case succeeds; it validates the diagnostic path, not a fix for intermittence.

References: [NET-4E6](net4e6-client1-continue-admission.md),
[NET-4D5B-R](net4d5b-ready-stabilization.md),
[NET-4D5B-C](net4d5b-final-readiness-preview.md),
[NET-4E2A](net4e2a-native-runtime8-bootstrap.md).
Private evidence: `local/net4e6a-review-v1/`. Original failed evidence stays in
`local/net4e6-review-v1/network/`; no log or binary is added to versioned files.

## Original failure and chronology

The planned33-case regression suite stopped at case9, `baseline-n4-C`:
**8 pass,1 fail,24 unexecuted**. The affected process is harness endpoint
`N4D2BH2`, the third process started sequentially for N=4/C. Its OS PID was not
retained in the original evidence; the name is not a demonstrated native EA
machine index. No native Create/Join/Start commands ran (`timeline=[]`).

| Observation | Evidence and limit |
| --- | --- |
| H0 and H1 bootstrap | Each records two real Hello/Ready registrations, two successful `WSAStartup` audits and `NET4D1-READY`. No EA lobby/session is established yet. |
| H2 frontend component | `N4D2BH2.log:2`: catalogCount16, selectedMetadata13033472, readyButton6314468, threadData11906796, `vmHeld=true`. This is a completed frontend component snapshot, not the later wait's VM ownership. |
| H2 registration begins | Log:85: `[net3-registration] override=0`; registration is neutral, not CLIENT. |
| Real Hello | Controller monotonic receipt3462.995958ms: H2 sent opcode1, stream0, a0/b0, empty body. |
| Relay response | Relay observation3462.910333ms: registration accepted. It emits Ready using its ordinary implementation. |
| JavaScript sees Ready | Controller monotonic receipt3463.282083ms: H2 received opcode8, stream0, a50331658 (`10.0.0.3`), b0, empty body. |
| Runtime fails startup | Log:86: `relay startup timeout; no Winsock success`; no `[net1-event] op=8`, successful `WSAStartup` audit or `NET4D1-READY`. |
| Controller ends case | `first-failure.json`: existing20-second controller deadline reports `Native bootstrap timeout N4D2BH2`. The existing runtime deadline is10 seconds after callback setup. |

The controller timestamps are receipt of child IPC, not native instruction or
network latency timestamps. In particular, relay logging can precede receipt
of the child's send notification. The saved child file concatenates stdout
and stderr sections; its line order is not a globally timed event stream.
Neither the exact C++ timeout time nor the SDK callback's invocation time was
captured. No fourth endpoint was started after H2 failed.

This is not merely a missing final stdout acknowledgement: C++ itself reports
startup failure. However, absence of the post-processing op8 audit alone cannot
distinguish no handler, a callback rejected before that audit, delayed dispatch,
or publication followed by another lifecycle change. There is no recorded fatal
WASM exception, close/error callback or diagnostic-bound termination in H2.
That does not supply missing callback/owner observations.

## Exact executable inspected

The failed command names `build/net4d2b-harness-v3/net4d2b_race.js`, fixture
`build/net4d2b-frontend-fixture-v3`, modeC, and the original private resource
copies in `local/web-data-glide3-five-fog-v1`.

| Available baseline artifact | SHA-256 |
| --- | --- |
| `net4d2b_race.js` (485668 bytes) | `6c0120fb8bfd147806be534043a9f52e67e99ce121a87ebfa4c6df9d4d6332d1` |
| `net4d2b_race.wasm` (2698516 bytes) | `0ebc18ca9fb84afc0fdd09b6153de4064c12d2daaf1094bcb2013d0a1a81af05` |
| Fixture header | `7461695234fce25e3d36b136c2885c7184c3c65b90484f39934cd0f6a293f1c0` |
| Linked old `web-net4b-fix-v1/libnfs_core.a` | `d15cefb4ce1c5bdd5eaada760160a27b6d7d5b252856699ccd172ff6a450b127` |

Fixture, core and both old admission header hashes match the existing
`net4d1-inputs.json` manifest. The original failed runner did not record JS/WASM
hashes at process creation: the above are the available artifacts inspected
and pinned for the new diagnostic, not a newly invented historical measurement.
Disassembly of that WASM confirms the actual startup order, callback table
entries22/23 and state addresses described below. This is the old baseline,
not the unpublished NET-4E6 game binary; CLIENT1 cannot have executed in this
pre-Create/Join failure. Environmental correlation is not a substitute for that
limited conclusion.

## Actual Ready path and queues

`Ready` here means **relay-control opcode8**, not EA Runtime8, input-ring credit,
the lobby Ready button, Continue1 or the two native startup barriers.

| Boundary | Real implementation |
| --- | --- |
| Runtime setup | `scripts/run-net4d2b-race.cjs:8–23`: real Node WebSocket subclass, private MEMFS/resource copies, `onRuntimeInitialized`, original `callMain`. The independent `addEventListener('message', …)` records wire arrival even without an SDK `onmessage` handler. |
| Original frontend/provider | `tests/net4d1_start.cpp:58–72`: original CRT/frontend setup, then original `49f150`; only after it returns is `NET4D1-READY` printed. `experiments/net4d1b/frontend.h:5–18` supplies the preceding real resource/menu preparation. |
| Socket creation/handlers | `experiments/net1/guest.cpp:381–400`: `websocket_new`, store atomic handle, separately install **open, message, close, error**, in that order. Each setter is a synchronous main-thread proxy; its return is currently ignored. |
| Hello | `guest.cpp:332–348`, `openCallback`: check event/current socket, derive neutral/override registration, encode and send Hello. |
| Real Ready generation | `experiments/net1/relay.cjs:25–33`: validate Hello, allocate endpoint address, emit the24-byte Ready envelope once. The test capacity overlay in `experiments/net4d1/relay.cjs` changes endpoint capacity, not Ready semantics. |
| SDK handler | Actual baseline JS:10171–10192: `onmessage` allocates/copies the ArrayBuffer into WASM, fills the SDK event, **directly** calls table entry23, then frees the copied payload. The `thread` argument does not enqueue this callback in this SDK implementation. |
| C++ acceptance | `guest.cpp:360–372`, `messageCallback`: event/current socket guard, binary/envelope decode, role-control discrimination, then `transport.receive`. Only afterwards is `[net1-event] op=8` printed. The `socket=0` in that audit is the **envelope stream ID**, not the WebSocket handle. |
| Publication | `experiments/net1/stream.h:69–95`: mutex-owned `ready=true`, assigned address, increment64-bit revision, notify. Ready is a persistent flag, not an item in an EA/stream receive queue. The decoded message owns its data; no SDK payload pointer is retained after the callback. |
| Startup observation | `guest.cpp:401–409`: inspect ready/dead/revision under the same transport mutex; success fills WSADATA, increments startup count and audits WSAStartup. It does not invent a successful network return on expiry. |
| Waiting/readmission | `guest.cpp:293–302`: retire/release current VM context, wait with predicate `revision changed || dead`, then readmit through existing FIFO. The condition-variable wait releases its transport mutex while asleep. |
| Cleanup/lifecycle | `guest.cpp:411–419`: final cleanup atomically clears socket, closes/deletes it, resets ready/dead/role data. Revision is **not reset**. SDK delete clears handlers and frees its reusable handle. |

The SDK implementation is additionally verified in installed
`../emsdk/upstream/emscripten/src/lib/libwebsocket.js:149–174,227–306`, and
**in the generated JS actually loaded**, not inferred solely from SDK headers.
Its event buffer is a singleton; callbacks are direct on the main JS runtime
thread and copy/decode synchronously. No evidence demonstrates corruption of
that buffer. It is not legitimate to infer an EA receiver/VM deadlock from a
missing relay Ready.

A missed condition-variable notification **alone** cannot explain a permanent
miss if Ready was published and remains true: startup checks the level under
the mutex before/after each wait. Likewise, pure FIFO readmission delay after
durable publication would delay success, not establish the observed false-ready
timeout. An intervening reset, callback rejection or missing publication still
requires evidence. No lock/clock/FIFO change is justified here.

## Passive boundary diagnostic and one targeted execution

Added only:

- `experiments/net4e6a/ready_boundary_trace.cjs`: opt-in Node preload, accepting
  exactly the JS/WASM hashes above. It instruments that JS **in memory**, never
  overwrites generated files or SDK sources. It adds markers inside the SDK's
  handler construction, without an external callback wrapper or extra invocation;
  the original WASM callback calls and ABI remain unchanged. It records allocation, setter
  begin/end, SDK event entry, payload allocation, before/after the real WASM
  callback and delete. There are no extra native calls or locks.
- `tests/net4e6a_ready_trace.cjs`: offline checks for opt-in isolation, binary
  pins, rejection of changed source, transformed-JS syntax and preservation of
  callback/proxy/allocation call counts. No synthetic event or Ready is emitted.

The existing setter-only `experiments/net4d5b/ready_trace.cjs` supplies real
event/handler-presence observations without wrapping/invoking handlers. Both
observers buffer records and flush on exit/owned SIGTERM, not per event.
The new observer is capped at256 records per process, with an explicit drop
count. It uses `process.hrtime.bigint`, PID and sequence, plus socket allocation
order. SDK handles can be reused after delete; pair them with allocation order
and the existing tracer's unique WebSocket-object ID, not only numeric handle1.
Each observer has a process-local origin; no cross-process latency calibration
is claimed.

The pinned WASM disassembly identifies host linear-memory offsets205652 (atomic
WebSocket),203376/203377 (ready/dead),203368 (revision), and table entry23
(`net1::messageCallback`). The observer reads them only. **Transport samples are
unlocked and approximate**, not coherent mutex snapshots; only the socket read
is atomic. `wasm-enter` means immediately before the actual table call, not a
new C++ statement before its socket guard. A callback blocked internally needs
further passive C++ boundary markers in a separate diagnostic fixture.

Executed **one** N=4/C case using the original runner and original WASM, with
these diagnostics. No matrix or success-search loop was run. Existing controller
deadlines/polling were left unchanged; no new synchronization timer was added.

| Result | Scope |
| --- | --- |
| Four independent processes bootstrap | Pass; original native frontend/provider path. |
| Eight bootstrap registrations | Actual Ready reached SDK/table23; sampled ready0→1 and revision+1; event socket equals current handle; runtime startup/NET4D1-READY succeeds. |
| Existing case's subsequent Create/Join/Start | Pass; four further real registrations,12 Ready total. These later exchanges are separate from the eight bootstrap registrations. No graphics world/pause/Continue claim. |
| Callback time observations | Inclusive pre/post-call intervals about0.016–0.232ms across12 Ready calls. Instrumented observations, not calibrated callback CPU or a performance comparison. |
| Trace bounds | One process reaches256 records during later lobby traffic (242 additional points counted/dropped); all bootstrap and registration boundaries precede this cap. Other three processes have no boundary drops. Later completeness is not claimed. |
| Original failure | **Not reproduced or explained**. The single success does not replace8/9 with a green33-case matrix. |

Evidence: `targeted-baseline-n4-C/`, `boundary-trace/`, `audit-evidence.json`,
`identity.json`, `targeted-run.{stdout,stderr}`. An initial offline summarizer
incorrectly expected revision1 after every registration and stopped on its own
assertion. Correcting it to check the actual before+1 transition required no new
runtime execution; `analysis-note.txt` retains that distinction.

### Reproducible diagnostic command

Choose a fresh ignored output/trace directory; do not reuse/erase prior evidence:

```sh
source ../emsdk/emsdk_env.sh
node tests/net4e6a_ready_trace.cjs
mkdir -p local/net4e6a-capture-NEW/trace
NFS_READY_TRACE="$PWD/local/net4e6a-capture-NEW/trace" \
NFS_READY_BOUNDARY_TRACE="$PWD/local/net4e6a-capture-NEW/trace" \
NODE_OPTIONS="--require=\"$PWD/experiments/net4d5b/ready_trace.cjs\" --require=\"$PWD/experiments/net4e6a/ready_boundary_trace.cjs\"" \
node scripts/run-net4d2b-race.cjs \
  build/net4d2b-harness-v3/net4d2b_race.js \
  build/net4d2b-frontend-fixture-v3 local/web-data-glide3-five-fog-v1 \
  local/net4e6a-capture-NEW/case 4 C
```

This is an evidence-capture recipe, not an instruction to rerun until green.
It uses the existing ephemeral loopback relay, not the user's port8004 service,
and never mounts IndexedDB. Instrumentation can affect the suspected timing;
this successful capture is not proof of absence of a race. No Safari run,
multiplayer race or new build is claimed in NET-4E6A.

## Hypotheses and the next discriminating evidence

| Candidate | Status | Required failing-run observation |
| --- | --- | --- |
| Open/Hello before message-handler installation | Plausible initialization-order vulnerability: separate synchronous proxies install open first. **Not observed** in the original or new trace. | A real Ready event with handler absent, and installation after that event on the same WebSocket generation. No buffering/replay is currently provided by the SDK. |
| Handler installed but SDK/WASM dispatch stalls | Unexcluded. The independent JS listener does not prove SDK invocation. | SDK entry, allocation boundaries, table23 pre/post-call; exception/termination evidence if post-call is missing. |
| C++ socket mismatch/invalid envelope | Unexcluded historically; the wire envelope is valid but the SDK event/current socket were not recorded. | Actual C++ entry and guard outcome, both socket IDs/generation, isText/length/decode result before early returns. New SDK samples narrow this but do not replace an actual guard-outcome marker. |
| Publication/cleanup/lifecycle race | Unexcluded; successful capture shows handle reuse and revision retention as expected. No failed-run cleanup/reset is recorded. | Mutex-owned ready/dead/revision immediately at publication/reset and startup checks, with lifecycle generation and callback thread. Never hold a guest/transport lock across a diagnostic proxy. |
| Waiter stuck after publication / ownership delay | No failed owner sample; cannot be inferred from a prior `vmHeld=true` frontend snapshot. Pure lost-notify is insufficient by the level predicate. | Startup wait stages, ready observation, VM owner/depth/contenders correlated with the actual publication. Add only if the failing trace gets this far. |
| Harness only loses its completion notification | Insufficient as the whole explanation: actual C++ startup timeout is recorded. | Distinguish successful WSAStartup with lost stdout from runtime failure. The original case shows the latter. |

There is **no deterministic reproduction of the failure**. Forcing delayed
installation or delivering a fabricated Ready would test a constructed scenario,
not prove the historical cause, and was not done. No corrective reorder or
transport queue is authorized by the present evidence.

## Historical comparison and publication gate

NET-4D5B-R's two failures also show JS Ready without runtime op8, but affected
the old D3 N3/B,C first CLIENT, unlike this old D2B N4/C third process. The shared
symptom bounds the same delivery/acceptance region; it does **not** demonstrate
the same root cause. Historical56 bootstrap trials and33/33 traced regressions
were successes, not a readiness repair. NET-4D5B-C publication had a specific
user exception. That exception is not reused to disregard NET-4E6's new failure.
NET-4E2A's missing initialized world/input consumer is later than this bootstrap
and cannot explain a relay-control registration gap without new evidence.

To unblock publication under the current gate:

1. Capture a failing lifecycle with the boundaries above, or a faithful
   deterministic reproduction of that lifecycle. Demonstrate where progress
   stops; absence of a post-processing audit is insufficient.
2. If a defect is demonstrated, separately authorize/implement only the proven
   correction, then test its formerly failing ordering and negative/lifecycle
   controls without fabricated responses or timing workarounds.
3. Complete the interrupted network/readiness gates and retain their original
   failures alongside new results. A successful repeated case alone is not a
   causal explanation and does not clear the gate.

If only non-reproduction remains, a new explicit publication exception would
be necessary; **none is presumed or requested as a substitute for this audit**.
No further manual race test is needed to investigate this bootstrap boundary.

## Preservation

No pre-existing production, harness, SDK or admission source is modified.
CLIENT1/HOST1/HOST9/CLIENT9/Runtime8, FIFO, native callbacks/protocol/clocks,
graphics, persistence and saved data stay unchanged. Only the new diagnostic
preload, its offline safety test and this report are added. The existing
NET-4E6 directory remains unserved. SHA checks cover114 protected artifacts,
eight unrelated files, all pre-existing nonignored files and subsequent
protected D3/D4B/E2B/E4 previews: zero mismatches, including all967 pre-existing
nonignored files and the10 E2B/E4 served artifacts. Branch `port-web`, checkpoint `2aebc321`,
unchanged; no cleanup, commit or push.
