# NET-4E9 — Root cause of the preserved Ready bootstrap failure

## Conclusion and scope

**The NET-4E8 case12 failure is an initialization-order race in our WebSocket
adapter. The real relay Ready is dispatched before the SDK message handler
exists. It never enters the SDK-to-WASM callback, so C++ cannot publish it.**

Creating the socket and installing each handler are separate synchronous
main-runtime proxies. They are ordered on the calling pthread, but are not one
uninterrupted main-runtime operation. The already-installed open handler sends
Hello; the relay can answer before the pthread's next setter executes.

This is demonstrated for the retained Node/WASM N=8/C failure. It is not a new
EA barrier, HOST1 admission, VM/FIFO defect, native-clock fault, or proof that
all historical Ready failures have this cause. There is no new execution,
reproduction campaign, functional change or preview in this audit.

References: [NET-4E8](net4e8-host1-continue-admission.md),
[NET-4E6A](net4e6a-ready-bootstrap-audit.md),
[NET-4E6B](net4e6b-ready-causal-capture.md),
[NET-4E6C](net4e6c-network-matrix-preview.md).
Private read-only analysis: `local/net4e9-review-v1/`.

## Exact failed case and causal sequence

The original gate stopped with11 passed cases, case12 failed and21 unexecuted.
The controller reports `Native bootstrap timeout N4D2BH7`, with no Create/Join/
Start commands issued (`timeline=[]`). The endpoint name is a harness label,
**not an established native EA machine7**. This is neutral registration before
an EA session, not an eight-player race.

Executable: `build/net4d2b-harness-v3/net4d2b_race.js`, old NET-4D2B baseline:

| Artifact | SHA-256 |
| --- | --- |
| JS |`6c0120fb8bfd147806be534043a9f52e67e99ce121a87ebfa4c6df9d4d6332d1`|
| WASM |`0ebc18ca9fb84afc0fdd09b6153de4064c12d2daaf1094bcb2013d0a1a81af05`|
| Fixture |`7461695234fce25e3d36b136c2885c7184c3c65b90484f39934cd0f6a293f1c0`|

The matrix pins these before execution. Available binaries still match, and
they match the earlier successful NET-4E6C N=8/C case. HOST1 is absent from this
old executable. The two retained observers are active before bootstrap.

`local/net4e8-review-v1/network-local/baseline-n8-C-trace/trace-83407.jsonl`
contains the complete following sequence for one WebSocket object (ID1):

| Line | Local monotonic ms | Observation |
| --- | ---: | --- |
|1|338.314791|Real WebSocket created.|
|2|341.277375|Install open handler.|
|3|344.610625|Real open event; handler is a function.|
|4|345.709958|Real message event, opcode8/Ready; message-handler type is **object**, not function.|
|5|345.824000|Install message function, after that Ready dispatch.|
|6|345.954583|Install close function.|
|7|346.203708|Install error function.|

The tracer records `typeof onmessage`, not its literal value; it is consistent
with the initially unset/null event handler. The decisive evidence is both the
absent function at dispatch and the independent SDK trace with **no message
callback entry/call at all**. No discarded payload is reconstructed or replayed.
The same-observer separation of0.114042ms establishes ordering in this
instrumented run, not a timing threshold or failure-rate estimate.

The matching `matrix-83407.json` contains15 records, zero drops:

- `preload-armed → module-instrumented → before-bootstrap`.
- Open setter begin/end, real SDK open entry, table22 call and return.
- Message/close/error setter begin/end, but no SDK message entry, table23 call
  or message return. Sampled ready/dead/revision stay0 at these boundaries.
- Exit143 at19959.8565ms is owned test termination following the timeout,
  not the cause of the earlier missed event.

The original wire log independently records this endpoint sending Hello and
receiving one24-byte Ready envelope (stream0, address `0x0300000a`, no payload).
`N4D2BH7.log:85–86` records the original registration callback, followed by
`relay startup timeout; no Winsock success`. No native Ready marker is printed.
The seven other endpoint captures progress; this is the only armed child with
no message SDK dispatch. The controller starts endpoints sequentially and
identifies the failed bootstrap by name; no EA identity is inferred from a PID
or file suffix. Timestamps from different observers/processes are not subtracted.

## Code and actual runtime contract

| Boundary | Location and verified behavior |
| --- | --- |
| WASM initialization |Loaded JS `net4d2b_race.js:12225–12227` calls `initRuntime` before `onRuntimeInitialized`; runner `scripts/run-net4d2b-race.cjs:17–22` then stages private resources and calls main. Failed SDK trace sees initialized runtime before bootstrap.|
| WebSocket creation |`experiments/net1/guest.cpp:397–398` creates on the main runtime, then publishes the atomic `websocket` handle. SDK `libwebsocket.js:278–308` creates the real JS socket, sets arraybuffer mode and allocates its SDK handle.|
| Separate installation |`guest.cpp:400–403` installs **open, message, close, error** in four calls; return codes are ignored. Each SDK setter has its own synchronous proxy, not a grouped transaction.|
| Actual generated proxies |Loaded JS:10111–10128 (`new`, proxy53),10171–10192 (`message`, proxy57),10195–10209 (`open`, proxy58). Each pthread call independently invokes `proxyToMainThread(...,1,...)`; implementation1096–1131 synchronously completes that individual request.|
| Hello and real response |`guest.cpp:339–351` open callback validates the socket and emits original Hello. `experiments/net1/relay.cjs:25–33` registers the endpoint and emits Ready once; the test overlay `experiments/net4d1/relay.cjs:7–22` changes capacity/address lists, not this handshake.|
| Handler behavior |SDK `libwebsocket.js:229–275`, loaded JS:10177–10190 assign `socket.onmessage`. Only when invoked does it allocate/copy bytes, call table23 and free them. It neither queues pre-handler messages for C++ nor replays them when a function is later assigned. The callback-thread parameter does not add another delivery queue in this installed implementation.|
| Original C++ acceptance |`guest.cpp:364–375`: current-socket check, binary/envelope decode, optional role-control filtering, `transport.receive`, then bounded event audit. None of this executes for the missed Ready.|
| Native publication |`experiments/net1/stream.h:69–95`: under transport mutex, set ready/address, increment revision, notify. This Ready flag is relay control, unrelated to EA pause/barrier8 or the lobby Ready button.|
| Wait and timeout |`guest.cpp:405–407` checks ready/dead under that mutex, releases/reacquires VM using `wait` at299–306, and returns real startup failure after its unchanged10-second bound. A later handler installation cannot recover an event already dispatched.|

The retained baseline WASM disassembly independently confirms the order of all
five imports in its actual startup packer (`baseline.wat:33199`), plus the
original open/message callbacks and Ready store identified in NET-4E6A.
This is not a conclusion based only on current C++ source. `local/net4e9-review-v1/
baseline-startup.wat` and `native-order.json` retain the inspected function/order.

**Initialization invariant violated:** before permitting the open callback to
send Hello, the receiver and failure handlers for that same socket generation
must be installed, with a valid published native handle and live WASM runtime.
The runtime/handle exist in this failure; receiver installation is late.

Synchronous completion of one proxy does not prevent unrelated event-loop work
between that proxy and the next. The WebSocket standard schedules open/message
delivery as tasks; it does not promise to replay an event for listeners added
after dispatch. This behavior is compatible with the
[WebSocket protocol-feedback contract](https://websockets.spec.whatwg.org/#feedback-from-the-protocol),
not evidence that WebSocket/Node violates it. Our cross-thread setup incorrectly
relies on a single-task guarantee while using separate main-thread requests.

## First divergence versus NET-4E6A/B/C

| Evidence | What it proves / does not prove |
| --- | --- |
| E6A original N=4/C failure |JS observed Ready and C++ timed out, but no failed listener/SDK boundary existed. Root cause remained unknown then; do not retroactively assign this capture to that PID.|
| E6A targeted successful old-binary run |Real SDK/table23 path and ready publication worked. It did not explain the earlier failure.|
| E6B bounded24/24 campaign |96 processes,192 real Ready events,96 C++-instrumented acceptance/publication/observation paths. In every case installation preceded Ready. These successes show the correct path when ordering happens to be safe, not a fix or absence of a race.|
| E6C complete33/33 gate |Same old N=8/C binary succeeds. Rechecked eight original process traces for this exact case:24 real Ready arrivals, all handlers installed and24 corresponding real native-return samples ready1/dead0, corroborated by C++ startup audits and harness milestones.|
| E8 preserved N=8/C failure |The first demonstrated divergence is **Ready dispatch before message installation**, followed by no SDK message call. This completes the boundary missing in the earlier failed capture.|

For the matched successful N=8/C case, same-observer installation-to-Ready
separations span0.706334–4.602417ms. For the failed socket the order is reversed.
These instrumented local observations explain neither scheduler frequency nor
failure probability. They do not authorize increasing timeouts or adding sleeps.
Counts of later callbacks with persistent ready1 are not counted as extra Ready
messages: the audit pairs the actual opcode8 positions with corresponding SDK
calls/returns, separately for each object/process.

The independent wire listener is installed by the harness constructor
(`run-net4d2b-race.cjs:13–15`), so it can observe a real message without an SDK
handler. The passive setter tracer (`experiments/net4d5b/ready_trace.cjs:10–15`)
reads the handler type and forwards its setter unchanged. The SDK observer
(`experiments/net4e6b/capture.cjs:8–21`, used by E6C) adds markers but preserves
callback count, arguments, ordering and results. Instrumentation can affect
when the race occurs; the production code permits the interleaving and has no
handler-ready guarantee. No uninstrumented failure rate or Safari reproduction
of this precise gap is claimed.

The failure is therefore localized **before C++ acceptance and publication**.
No transport receive queue held the message; no C++ guard rejected it; no VM
readmission or lost notification is needed to explain it. Pure missing notify
cannot recover or cause this particular no-publication path. No reset/dead or
cancel transition is evidenced before the timeout. Older failures with less
coverage remain individually unclassified.

## Minimum complete proposal — not implemented

Use one short synchronous main-runtime setup operation for **socket creation,
publication of its real native handle, and all four existing SDK handler
installations**, before returning to that runtime's event loop. Preserve the
existing callbacks, URL, Hello/Ready envelopes, roles and later startup wait.

The installed SDK provides a suitable public dispatch mechanism:
`emscripten_proxy_sync` (`system/include/emscripten/proxying.h:60–67`), targeting
`emscripten_main_runtime_thread_id` (`threading.h:51–52`), with direct execution
when already on that runtime. Exact queue choice and cancellation/error cleanup
must be checked during implementation. No removed/deprecated proxy signature
or internal JS socket-table manipulation is required.

The helper should:

1. Create once through the existing SDK API on the main runtime; publish the
   actual atomic handle **inside the helper**, before any real callback can run.
2. Install message, close, error and open using the original callback pointers
   and thread-context argument, checking every actual result. Keep the helper
   nonblocking, without VM acquisition, guest work, transport waits or event-loop
   yields. On this runtime the SDK imports execute locally rather than adding
   four separate proxies. Actual open/Ready events run only after setup returns.
3. Report creation/registration failure honestly, retire only the new socket
   generation and leave no usable partial handle. No automatic second creation,
   synthetic callback, replay buffer, resend or success fabrication.
4. Leave successful callbacks and native publication/WSADATA path unchanged.
   The helper must not wait for Ready or invoke open/message callbacks itself.

This is a proposal confined to transport initialization, not a VM-admission
change. Preserve N=2 behavior and participant independence; no broadcast, relay
or native EA protocol change is needed.

**A setter reorder alone is incomplete.** Message-before-open would close the
observed Hello→Ready gap, but separate creation/setter proxies still allow the
real open event to occur before open installation, or error/close before their
handlers. Moving creation plus setters into one main-runtime operation closes
those setup windows together. Likewise, grouping creation/setters but assigning
the native handle only after returning to the worker creates a new socket-guard
race. The helper must publish it before callbacks become dispatchable.

Future acceptance should inspect the formerly failing ordering with actual
relay responses, first confirming the main-runtime critical setup boundary and
callback identity/count, then cover startup from worker/main, creation/setter
errors, close/delete/recreation, cancellation and generation isolation. Use
bounded runs for N=2,3,4,8, all33 original matrix cases, retained passive Ready
traces, current HOST1 guards/components and existing ABI/FIFO/transport/resource/
launcher/persistence/GPU checks. Every real Ready must have one original SDK
call, native acceptance/publication and startup observation; keep all failures.
No artificial delayed handler, fabricated Ready or rerun-to-green is needed to
establish the cause already captured. A correction still needs implementation
and validation; this audit alone does not unblock NET-4E8 publication.

## Evidence and preservation

Only this report is added to nonignored project files. Private `analyze.py`
asserts unchanged binary identities, failed ordering/no SDK message, matched
successful Ready calls, and original compiled setup order; it executes no
network/runtime. `comparison.json` retains its results. All E6/E8 original
captures, including failed/positive executions, are read in place and unchanged.

No production, diagnostics, admissions, SDK, harness or test source is changed.
No builds, matrix reruns, Safari runs, synthetic events, retries, sleeps, preview,
cleanup, staging, commit or push. Baseline N=2,114 protected artifacts, eight
unrelated files, saves, main URL and prior previews remain unchanged. Integrity
results are retained privately alongside this audit.

Final checks: all995 preexisting nonignored files match their initial hashes;
all114 protected artifacts, eight unrelated files and26 additional prior
preview/probe artifacts match. The only new nonignored file is this report;
`git diff --check`, local reference checks and preserved chronology assertions
pass. No functional tests are rerun to replace the failed matrix result.
