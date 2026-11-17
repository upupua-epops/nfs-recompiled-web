# NET-4D5B-R — Ready delivery diagnosis

## Decision

**The previous failure was not reproduced and its cause is not demonstrated.**
No production correction is applied. The new independent network/readiness suite
passes33/33, but this does not explain or erase the two original failures. Under
the explicit stop condition, remaining CPU/GPU validation and preview publication
remain stopped. There is no new preview URL or multiplayer Safari test.

Baseline and original failures:
[NET-4D5B](net4d5b-loading-vm-admission.md). All ten grouped admissions and all
previous admission policies are unchanged in this task.

## Which Ready failed

The affected `Ready` is **relay-control opcode8**, acknowledging a real WebSocket
registration. It is not an EA payload, the lobby ready flag or either native
readiness barrier1. Original execution is:

1. `experiments/net1/guest.cpp:369`, `startup`: create the real WebSocket on the
   main runtime thread. The guest caller uses separate synchronous SDK proxies
   to install the callbacks at384–387.
2. `openCallback`, same file:323: send original relay `Hello` (opcode1), using
   automatic neutral registration before Create/Join.
3. `experiments/net1/relay.cjs:25–33`: accept that Hello, assign an address and
   send the actual original Ready. The relay is not changed by this task.
4. `messageCallback`, `guest.cpp:348`: check socket identity, decode the actual
   envelope and call `transport.receive`. `experiments/net1/stream.h:71` handles
   Ready by setting `ready` and the assigned address; the existing revision and
   notification mechanism wakes the waiting consumer.
5. `startup:389–397`: observe transport readiness and complete the original
   Winsock contract. The original10-second timeout remains unchanged.
6. Only later does the original frontend reach Create/Join, native lobby Ready,
   Start or the native EA Loading barriers. No new Loading scope can explain a
   pre-bootstrap failure without additional evidence.

The two original N3/B and N3/C failures occurred in the unchanged NET-4D3 reference
binary, on the first CLIENT, before `NET4D1-READY`. Their controller timelines
contain **zero native commands**. The real relay sent Ready and the CLIENT wire
observer saw it near1177.85ms /949.34ms. There is no corresponding runtime
`[net1-event] op=8` observation in that CLIENT's log; Winsock subsequently reports
`relay startup timeout; no Winsock success` and the controller times out during
bootstrap. The raw wire observation alone does not prove that the runtime's
message handler existed or executed, passed its socket guard, or published Ready.

## Passive instrumentation and measured results

New test-only files:

* `experiments/net4d5b/ready_trace.cjs`: optional Node preload observing actual
  WebSocket creation, callback-property installation and real open/message/close/
  error events. It records handler presence on a real Ready event. The final
  version forwards the **same handler object** to Node's native setter; it does
  not replace, invoke, queue or replay that handler. There are at most160 trace
  records per process, buffered in JavaScript and flushed on owned test exit.
* `scripts/run-net4d5b-ready.cjs`: run the **existing original NET-4D3 frontend
  bootstrap** in three independent processes with their private VM/resources,
  stopping before Create/Join/Start. It uses the existing native child driver,
  existing ephemeral relay and original generated JS/WASM. Each trial has a new
  relay and fresh processes. No guest state, Ready, ACK or return is supplied by
  this controller. A timeout/failure is retained and yields unsuccessful status.

Timestamps are per-process monotonic `process.hrtime.bigint` observations. They
are not guest clocks or cross-process synchronized measurements. The existing
controller's wire timestamps locate the old failures but cannot retroactively
supply their missing installation/callback markers.

| Independent series | Outcome | Captured actual Ready events |
| --- | --- | ---: |
|16 three-process bootstrap trials, first tracer version flushing each event|16/16 pass|96|
|40 three-process bootstrap trials, buffered tracer|40/40 pass|240|
|Full33-case original NET-2/NET-3/readiness suite, buffered setter/event-only tracer|33/33 expected assertions pass|378|

The suite includes N2/3/4/8 and A/B/C policies, hence negative controls that
intentionally verify a bounded native stall under insufficient admission;33
passes do **not** mean33 successful whole-game starts or races.

In all captured Ready events, a message handler was already present. No captured
WebSocket open preceded its first message-handler installation. Minimum measured
installation→Ready gaps were0.500ms,0.481ms and0.463ms respectively. These are
instrumented successful executions, not timing guarantees. Six full-suite traces
hit the160-event cap after bootstrap; no completeness of later traffic is
claimed. The dedicated bootstrap traces did not reach the cap.

The first tracer version wrapped callbacks for invocation markers and performed
per-event disk writes. Those mechanisms can perturb the suspected interval.
The second series removed per-event I/O; the full suite additionally removed
callback wrapping. Even the final passive observation can alter scheduling,
so the lack of reproduction is not proof of absence.

### Harness precondition failures retained separately

The initial new controller used an11-character test name, violating the existing
native harness's ten-character assertion. It failed before any WebSocket was
created. The controller now uses a nine-character name. Those16 failed setup
attempts remain in ignored `observed/`; they are not Ready reproductions.

A first full-suite launch used an unquoted preload path containing spaces, so
Node could not resolve the mounted workspace path. All33 process-launch failures remain in
`traced-network/`. Quoting `NODE_OPTIONS` fixed only that harness invocation.
The valid full suite is separately stored in `traced-network-v2/`. Neither
setup fix changes production, native data, clocks or runtime initialization.

## Hypotheses and exact unresolved boundary

The installed SDK source `lib/libwebsocket.js:149–174,226+` and the actual
reference `net4d3_race.js:10171–10214` show synchronous separate setters.
The runtime currently installs **onopen before onmessage**. Its open callback
can send Hello immediately. Thus an interleaving in which Ready arrives before
the message setter is a credible initialization-order hypothesis. It is **not
observed in these runs**, and the SDK/code ordering alone is insufficient to
attribute the old failures to it. No speculative reorder, delay, deadline
increase, buffering/replay workaround or success fallback is introduced.

Other unexcluded explanations include callback dispatch/identity rejection or
another startup lifecycle dependency. The old data cannot distinguish them.
There is no evidence here that VM admission/FIFO, EA readiness, Loading or the
renderer caused the bootstrap failure.

A future failing trace must correlate these boundaries on the affected socket:

* Actual Ready event and whether the SDK message handler was installed then.
* SDK invocation and C++ callback entry, including event socket versus current
  runtime socket identity, before any early return.
* Decoding outcome and Ready publication (`transport.ready`, revision) versus
  the waiting startup's observation.

The new JavaScript observer supplies the first boundary. The old logs and new
successes cannot supply the latter two **for a failed run**. That is the exact
missing causal evidence; another successful rerun cannot substitute for it.
A deterministic forced delivery/installation interleaving would establish only
that controlled vulnerability, not by itself the cause of the two old failures.

## Reproduction and preservation

```sh
source ../emsdk/emsdk_env.sh
node scripts/run-net4d5b-ready.cjs local/net4d5br-bootstrap-NEW 40
# For an existing controller, quote the preload path inside NODE_OPTIONS:
NFS_READY_TRACE="$PWD/local/net4d5br-trace-NEW" \
NODE_OPTIONS="--require=\"$PWD/experiments/net4d5b/ready_trace.cjs\"" \
node scripts/run-net4d3-race.cjs \
  build/net4d3-harness-v1/net4d3_race.js build/net4d3-fixture-v1 \
  local/web-data-glide3-five-fog-v1 local/net4d5br-readiness-NEW 3 C
```

Create the explicit ignored trace directory before the second command; never
reuse a test output destination. Final evidence is ignored in
`local/net4d5br-review-v1/{observed-v2,buffered,traced-network-v2,summary.json}`.
Original NET-4D5B failures and six old successful reruns are preserved unchanged.

Only the two new diagnostic files and this report are added. There is no
production, SDK, relay, policy, rendering, persistent storage, physics, clock,
FIFO or stable-build modification. The114 protected artifacts, eight foreign
files and all908 pre-existing nonignored source files retain their hashes.
No database is accessed; no cleanup, commit, push or multiplayer Safari test.
No stabilization or complete Loading/racing acceptance is claimed.
