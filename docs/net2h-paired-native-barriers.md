# NET-2H: paired Node/WASM native barriers

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, `port-web`.
Scope: harness, tests and documentation only. Production NET-1/NET-2C/NET-2E
policies, shared runtime, game translations and previews are unchanged.
No browser or game session is run. Progress beyond Synchronizing in Safari
is still unvalidated.

## Results

Final evidence: ignored `local/net2h-paired-final-v3/results.json` and the
per-role/per-repetition logs alongside it.

* **20/20 paired retention16 cases** reproduce the client stop, then the host
  stop separately, and complete the entire original request/reply/ACK round trip.
* **20/20 paired sequence cases** complete
  `1,1,15,16,23,24,31,13,3,4,5,6` at **both** endpoints.
* These are 40 paired runs in 80 independent Node processes, with **520 matching
  barrier completions** and 520 original type-4 callback dispatches in total.
  An additional early-cancellation call is tested before traffic in each process.
* Each paired run establishes a real virtual TCP connection through the existing
  NET-1 relay over real loopback WebSockets. There is no replacement EA protocol,
  injected ACK, parent-generated EA payload or successful network stub.
* Positive handoffs preserve the whole CPU object and 280 bytes covering the
  active native frame; the complete barrier preserves its native callee-saved
  registers and ESP. Native request/ACK consumption, cancellation and shared
  connection changes are not rolled back by the helper.

These results validate **whole barrier functions called by original caller
fragments**, not full execution of their resource-loading callers or game Start.
In particular, the conditional branches are deliberately selected component
tests; their native frontend/mode guards have not been executed by this harness.

## Exact code, isolation and transport

Input executable SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The generator verifies the existing
`build/modern-glide3-game-generation-1080-v1` manifest and extracts **28 complete
translated functions** plus caller fragments. It independently compares **1,550
unique instruction sequences**, including caller argument setup/CALL bytes,
against the pinned PE. It checks the original type-4 callback table entry and
the native TCP method-table entry for `sub_4f7030`.

The two processes each have a private WASM memory, `WinApplication`, FIFO VM,
native connection fixture and MEMFS. Receiver threads use the existing
`win32::Thread` implementation, which registers a distinct guest thread ID and
TLS/FS context. The runner checks distinct process IDs and distinct main/receiver
guest IDs, host thread IDs and FS addresses within each process.

The established-EA-session fixture declares two machines, host/client roles,
active connections, TCP transport kind and EA session state3. Those are **test
preconditions**, not evidence that native game initialization/handshake ran.
Socket creation, bind/listen, connect, accept, select, recv and send execute the
actual NET-1 stdcall adapters. Callback installation uses original `sub_4a6410`;
the method/dispatch tables come from the pinned image. Critical sections use
real runtime `Initialize/Enter/Leave/DeleteCriticalSection` contracts and three
nonnull, distinct lock objects. No session or ACK word is changed to complete
a paired barrier.

For Node I/O, the test-only facade redirects the adapter's existing transport
wire to a mutex-protected outgoing envelope queue. The JS runner forwards its
opaque envelopes to the **unchanged** `experiments/net1/relay.cjs`, then delivers
received envelopes through the existing `Message::decode` and `Transport::receive`.
The relay listens on a fresh ephemeral loopback port, leaving servers8001/8002
untouched. Its test-only Origin allowlist accepts Node's absent Origin;
production relay defaults remain unchanged. The parent does not manufacture
Connected/Accepted events or EA data: those come from the real relay/native code.

No IDBFS mount, user storage controller, `/game` configuration or save file is
loaded. The only input copied to each private MEMFS is the derived PE memory
image. No display, WebGL context or real GPU retirement is claimed.

## Causal phase16 experiment

There are two explicit admission controls in the **test runner**, not a new
production scheduling rule. The sequence uses semaphores/condition variables,
real transport arrival and actual FIFO contention. No arbitrary delay decides
success. A 30-second outer watchdog only fails/terminates a stuck test.

1. Host executes original argument setup at `0x49bb07` and whole `sub_4a6a10`.
   It sends the native request through:
   `4a60e0 -> 4f5310 -> 512770/512630/512530 -> 5123b0 -> 4f7030 -> send`.
   `4f7030` generates the original two-byte length prefix and copies the actual
   four-byte EA payload. The parent only forwards the resulting envelope.
2. Client executes original caller `0x49bb83`, expected16, and retains its VM
   at `0x4a6b87`. Its receiver is genuinely queued for that VM. The bounded
   witness requires six received bytes, zero consumed bytes, zero read checks,
   zero recv calls, zero receiver entries, no original publication, depth1 and
   at least one real contender. At least 512 original pending iterations are
   counted **after** observing both queued bytes and the waiting receiver.
3. The runner enables **only the client's** test policy. The existing release
   hook runs while ownership is held, VM ownership is released and reacquired
   through existing FIFO. The receiver executes actual select and original
   `sub_4f6640`: native peeks, native header/size checks, native payload delivery,
   `5126f0/512650/5125b0/512470 -> 4a6440 -> 4a6c40`, then native recv consumption.
4. Original client `0x4a6cc7` publishes16. Its full barrier takes the matching
   branch, clears the request at `0x4a6c12`, leaves the native critical section
   and sends its original reply at `0x4a6c33`. It returns without cancellation.
5. The host's VM is **still not admitted by the test policy**. Its original
   reply now reaches transport: another six-byte pending witness at
   `0x4a6ab0`, ACK still zero, zero consumed/recv, depth1 and a queued contender.
   Its receiver may have entered select earlier; the log records that distinction
   rather than claiming it never ran. This separately demonstrates the host-side
   dependency which the Safari NET-2F capture could not yet establish.
6. Only then does the runner enable the host policy. Its receiver consumes the
   native reply and executes original `4a6440 -> 4a6c40`, publishing ACK16 at
   `0x4a6c84`. The original barrier consumes/clears that ACK at `0x4a6b60` and
   returns. Both roles report their original matching publication/clear/return
   sites and zero cancellation.

At completion each endpoint has TX=6, RX=consumed=6 and queue0. The payload's
padding byte is whatever the original native frame supplies; the harness does
not normalize it or require it to match the unspecified padding in Safari.
The parent validates type4, size, identifier and order, not an invented padding
field. Socket/WS teardown waits until both native cases have completed, so a
test-process exit cannot masquerade as an EA timeout or peer failure.

## Coverage by barrier

All rows below pass at both endpoints in every one of the 20 sequence runs.
Every request and reply is sent by the original code, delivered by the real
relay and processed by the original framing/EA handler. TX/RX/consumed per
endpoint is72 bytes for the 12-call sequence; its queue is empty at completion.

| Barrier IDs | Whole native barrier coverage | Caller/sideband coverage not established |
| --- | --- | --- |
| 1, twice | Separate invocations, original native argument setup and matching consumption on both roles. Repeated IDs tracked by ordinal. | Native lobby readiness gates, ready-record publication and complete `49abd0` are not executed. |
| 15,16 | Both resource-index argument variants; distinct host/client native callsites. Complete16 round trip also isolated causally above. | Complete `49bab0` and optional client metadata/chunk messages15/16 are not exercised. |
| 23,24 | Both `23+i` argument variants and both role callsites. | Host redistribution of car metadata/chunks17/18 and native resource completion are not exercised. |
| 31 | Matching type4 request/reply and native caller setup. | Record conversion after both resource loops is not executed. |
| 13 | Matching type4 request/reply and native caller setup. | The scene-mode guards deciding whether to take it, and local scene loading, are not executed. |
| 3,4 | Both matching type4 barriers in order, from their original call fragments. | No type5 configuration transfer, destination-byte validation or whole `4c5e80` execution is claimed. |
| 5,6 | Both matching type4 barriers in order, from their original call fragments. | No complete ring initialization, input/tag6 stream, world update or race-entry claim. |

The harness deliberately stops at this component boundary. Reaching a complete
`49bab0`/resource-load/Start-to-world test would require its real menu, car,
allocator, file and graphics initialization, not simply adding more expected
IDs. The existing headless bootstrap already stops at a desktop/display
dependency. No fake frontend, resource completion, input credit, clock or world
state is added to bypass that boundary. Barrier7/8 and other runtime-control,
teardown and result paths remain outside the candidate admission scope.

## Negative controls and invariants

The test-only policy admits only the two pending PCs, correct role, validated
caller scope and expected phase/index, mapped frame/connection, two-machine
TCP session3, no cancellation, unsatisfied request/ACK, valid peer/gate, real
VM ownership, depth exactly1 and real queued contenders.

Controls cover wrong PC/caller, non-owner host thread with otherwise valid
scope, depth2, no contenders, wrong role/transport/session, cancellation,
satisfied request/ACK, wrong phase, invalid frame, incorrect resource-loop
index, inactive connection and invalid peer index. The existing production
phase1/host15 helpers are explicitly checked to remain inactive for16.

Negative predicate fixtures temporarily arrange then restore exclusion values
**while the VM remains owned**; no original barrier/callback instruction runs
with their artificial satisfied-ACK value. They are not protocol-publication
tests. Separately, a whole native barrier entered with cancellation already set
returns without clearing it or producing traffic. Cancellation arriving during
a live peer transfer, native deadline expiry and actual game UI cancellation
remain outside the completed coverage.

For each successful test-policy handoff, exact CPU bytes and the native-frame
window compare equal before/after. The retirement hook must run before release,
and ownership must be restored by FIFO. Native callbacks may change shared
request/ACK state; those legitimate changes are retained. Critical enter/leave
counts balance, temporary guest allocations are freed and resource/thread
teardown completes. These checks exercise release-hook ordering, not real
GPU command retirement or graphical equivalence.

Two fixture issues were corrected during construction, without runtime changes:
PE `.bss` has no raw pointer despite its advertised raw size, so the loader must
zero it without shrinking the image; and direct C++ critical-section APIs take
**host pointers**, whereas stdcall wrappers translate guest numeric pointers.
The latter mistake also exists in the older bounded-poll fixture preparation;
that historical fixture was left unchanged and is not evidence for complete
cross-thread critical-section execution. NET-2H explicitly checks valid,
distinct lock objects and uses the real wrappers for native calls.

## Important correction to the proposed caller guard

The x86 prologue places the caller return PC at `[EBP+0x14]`, but our translated
direct CALL generally only does `cpu.esp -= 4` and invokes a C++ method: it
**does not materialize that return address in guest memory**. Reading that slot
cannot reliably authenticate the caller. No fake return PC is written by NET-2H.

Instead, this harness has a **test-only thread-local caller scope** associated
with the independently verified native CALL fragment and argument variant.
The policy validates that scope plus the real saved expected value and saved
ECX at `[EBP+0x0c]`. For production a generated host-side scope at audited CALL
sites, with correct nested restoration, is needed; a guest stack-return-address
guard alone would be incorrect. Native return addresses in NET-2G remain useful
evidence anchors, not reliable translated-memory contents.

## Minimum production proposal — not implemented

Use one opt-in NET-only pending-barrier policy for both roles, restricted to
the **12 audited native CALL sites** and their argument rules. Capture their
origin in a nested, host-side scope in the reproducible profile generator;
never change guest stack/register contents to identify the origin. Use exact
`15+i` / `23+i` bounds and the other fixed IDs, plus all state/ownership guards
above. Reuse existing retirement/unlock/FIFO readmission.

When this profile is enabled, replace the overlapping per-ID pending hooks
inside its scope with the one tested decision, rather than stacking multiple
handoffs at one native instruction. Keep the preserved NET-2C/NET-2E profiles
and artifacts unchanged for comparison. Do not include lobby reset, runtime
coordination, arbitrary same-number callers or other waits by coincidence.

The complete paired result now justifies testing a common **bilateral**16
boundary and the audited barrier contract. It does not establish that every
future wait is identical or that resource/configuration/input work succeeds.
Subsequent real two-Safari validation must still show native progress beyond
Synchronizing and identify the first remaining stop. No production correction
or new preview is included in NET-2H.

## Reproduction and checks

New files:

* `scripts/prepare-net2h-paired-fixture.py`: pinned extraction, byte/table checks,
  native caller fragments, image and output fingerprints; refuses existing or
  non-ignored destinations.
* `tests/net2h_paired.cpp`: test-only transport facade, real runtime threads,
  complete original functions, scoped admission experiment and negative controls.
* `experiments/net2h/CMakeLists.txt`: standalone Node/WASM target, importing the
  existing unchanged `build/web-net1-v1/libnfs_core.a`; no game target is built.
* `scripts/run-net2h-paired.cjs`: isolated process/relay orchestration, two-step
  causal16 release, byte/order/callback checks, bounded logs and watchdog.
* `tests/test_net2h_fixture.py`: five pinned-fixture/complete-function/image checks.

The only native-function replacements are explicitly named test allocator
boundaries `4e1620/4e1890`, backed by actual `MemMap` allocation/free. This is
**not the native CRT/game heap**. All other unexercised dependencies stop with
`NET2H-UNAVAILABLE` and their address; none returns synthetic success. The
existing SDK mprotect warning remains a host-permission limitation. The harness
does not execute a native timer thread: clock79c1a4 stays at its initial zero,
and completion is exclusively through messages, never forced deadline expiry.

Use existing installed SDK/tools and caches. Choose fresh ignored output paths
when regenerating; the tested fixture is `build/net2h-paired-fixture-v4`, target
directory `build/net2h-paired-wasm-v1`.

```sh
net2h_root="$(pwd)"
export EM_CACHE="$net2h_root/local/emscripten-cache"
export EM_PORTS="$net2h_root/local/emscripten-ports"
python3 scripts/prepare-net2h-paired-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net2h-paired-fixture-NEW
cmake -S experiments/net2h -B build/net2h-paired-wasm-NEW -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$net2h_root/../emsdk/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake" \
  -DNET2H_FIXTURE="$net2h_root/build/net2h-paired-fixture-NEW" \
  -DNET2H_CORE="$net2h_root/build/web-net1-v1/libnfs_core.a"
cmake --build build/net2h-paired-wasm-NEW --target net2h_paired
python3 tests/test_net2h_fixture.py build/net2h-paired-fixture-NEW -v
node scripts/run-net2h-paired.cjs \
  build/net2h-paired-wasm-NEW/net2h_paired.js \
  build/net2h-paired-fixture-NEW local/net2h-paired-NEW 20
```

The runner verifies the provided image/header fingerprints against the build's
configured fixture manifest and refuses a non-harness executable name. Its
one-millisecond Node I/O pump services WebSockets/IPC; it is not a guest sleep,
frame limiter, simulation tick or game pacing change. Timings/iteration counts
from this controlled experiment are not Safari performance measurements.

Compilation/link and five new Python checks pass. Existing 14 NET-1 profile
checks, NET-1 guest/address/connect, NET-2A, bounded NET-2B/C/E/F, FIFO admission,
pause input and Glide3 ownership/thread probes pass unchanged. Launcher,
persistence-controller and log-download Node tests also pass; those use isolated
doubles and do not access real browser databases. No new GPU/game run is claimed.

Integrity checks cover all 59 protected artifacts, all 317 production-source
fingerprints and the eight unrelated files. No cleanup, commit, push, stable
artifact replacement or saved-data access is performed. Previous pending work
is retained.

## Follow-up: NET-2I

[NET-2I](net2i-common-barrier-admission.md) adds an optional production-policy
mode to the same harness. Default NET-2H mode remains the separate test policy;
its original generated fixture and results are preserved. The new mode emits
the actual game caller scopes and exercises `net1::barrierAdmission`, including
additional identity, cancellation and publication tests. Its limits remain the
same component boundary described above. Real game startup is pending Safari.
