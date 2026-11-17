# NET-4E6B — Bounded causal capture of relay Ready

## Decision

**No failing bootstrap was captured. The cause remains unknown, and NET-4E6
is not published.** The fixed campaign completed24/24 bootstrap trials,
96 independent Node/WASM processes and192 actual relay Ready messages.
Half the trials use the exact old executable; half use a separate diagnostic
build with observations inside C++. Those96 instrumented registrations have
complete positive acceptance, publication and startup-observation evidence.
There is no failed/successful pair establishing the historical first divergence.

The original NET-4E6 network result remains **8 pass,1 fail,24 unexecuted**.
This campaign is not that33-case regression matrix and cannot clear its gate.
No Ready reorder, replay, retry, production correction or preview is introduced.

References: [NET-4E6A](net4e6a-ready-bootstrap-audit.md),
[NET-4E6](net4e6-client1-continue-admission.md),
[historical NET-4D5B-R](net4d5b-ready-stabilization.md).
All raw runs, including stdout/stderr, remain private in
`local/net4e6b-review-v1/campaign/`. No Safari test occurred.

## Scenario and identity

The failed scenario is N=4, modeC, original frontend bootstrap, sequential
process creation with the other bootstrapped processes kept alive. The affected
original endpoint was `N4D2BH2`. The new controller forks the **existing**
`scripts/run-net4d2b-race.cjs --child` with its same arguments, fixture,
resource inputs, native clock setup, admission selection and neutral automatic
registration. It stops before Create/Join/Start: that is precisely the stage
where the original failure occurred, not a replay of a multiplayer race.

| Arm | Executable | SHA-256 JS / WASM |
| --- | --- | --- |
| Original,12 trials | `build/net4d2b-harness-v3/net4d2b_race.js` | `6c0120fb8bfd147806be534043a9f52e67e99ce121a87ebfa4c6df9d4d6332d1` / `0ebc18ca9fb84afc0fdd09b6153de4064c12d2daaf1094bcb2013d0a1a81af05` |
| C++ diagnostic,12 trials | `build/net4e6b-ready-v1/net4d2b_race.js` | `778a2197d2c302f0018a2ba9f4a7358722aa9192758c8d613134f03e447999aa` / `466b8f9f24df570c43f3e49d7db26a4fc8a5f4cec6f29e65298396af9794860c` |

The private diagnostic uses unchanged `web-net4b-fix-v1/libnfs_core.a`
(`d15cefb4ce1c5bdd5eaada760160a27b6d7d5b252856699ccd172ff6a450b127`)
and the original fixture header
(`7461695234fce25e3d36b136c2885c7184c3c65b90484f39934cd0f6a293f1c0`).
These are checked against the old manifest before the campaign. Each process
specification records both executable hashes, PID association, trial, variant,
endpoint label and index. Node version is retained per capture.

The C++ arm is **not byte-identical to the old WASM**: it recompiles the existing
component source with a reversible diagnostic overlay and links the old core.
The original arm preserves the old WASM, adding JS observations only. Neither
arm enables CLIENT1/HOST9/Runtime8 or changes an admission policy. Current
source fingerprints and the exact overlay edits/outputs are retained in
`source/overlay.json`; removing those edits recovers the original guest source.
This distinction prevents treating a successful new build as a repair of the
old failure.

## Passive observation boundaries

All new source is test-only; pre-existing files are untouched.

- `scripts/prepare-net4e6b-ready.py` creates private copies of guest/stream and
  harness sources under the new ignored review directory. Include redirection
  is explicit; native fixture code and admission headers are reused unchanged.
- `experiments/net4e6b/trace.h` stores transitions in a fixed1024-record,
  append-only shared-memory buffer. Writers reserve a diagnostic index, fill an
  immutable record and release-publish its sequence. Readers acquire-load the
  publication flag. Missing/incomplete records and capacity losses are explicit.
  It adds no diagnostic mutex, allocation, proxy, wait or native-memory write.
- `experiments/net4e6b/capture.cjs` adds markers to the SDK JS **in memory**,
  retains its original direct table invocation and handler construction, and
  reads committed C++ records at owned process exit. Two read-only diagnostic
  getters expose buffer addresses before bootstrap. No callback is invoked by
  the observer. The256-record JS buffer is also bounded.
- The existing `experiments/net4d5b/ready_trace.cjs` remains unchanged and active.
  It observes real WebSocket setters/events, including actual Ready and handler
  presence, without wrapping or replaying handlers. NET-4E6A's preload and tests
  are retained unchanged; its old address pins are not incorrectly reused for
  the newly linked diagnostic WASM.

| Required boundary | Evidence |
| --- | --- |
| Diagnostic active before bootstrap | Per-process `preload-armed`, module hook and `runtime-before-bootstrap` before the original `onRuntimeInitialized` body/callMain. C++ buffer getter is checked in the diagnostic arm. All96 instances have these markers. |
| Effective message-handler installation | Existing setter observation plus SDK `install-begin/end`; actual setter return captured in C++ without changing how it is handled. All384 setter results in the C++ arm are0. |
| Open and real Ready | Unique JS WebSocket-object ID, open/message event, envelope opcode8, original child wire IPC and relay observations. Each neutral bootstrap uses two genuine registration lifecycles, not a retransmitted Ready. |
| Real WASM invocation | SDK `wasm-call/return`, callback table index, event socket and handler kind. The SDK calls a table function directly; it is not necessarily an exported C API. No invocation is fabricated. |
| C++ entry and guards | `OpenEntry`, actual socket/role decisions; `MessageEntry`, actual socket comparison, binary/decode result, payload length and decoded opcode; role-control consumption if applicable. The decoder's composite success covers its original size/header checks; no individual internal comparison is newly re-evaluated. |
| Acceptance/publication | Original `transport.receive`, then `ReadyPublished` under its existing mutex after ready/address/revision are updated; original notification follows. Decoder data ownership and SDK free are unchanged. |
| Consumer observation | `StartupObserve` under the original transport mutex, `StartupSuccess` after successful WSADATA validation/write, then `HarnessReady` at the actual original harness marker. Final WSADATA range validity follows from that successful original path; it is not a new bypass or synthesized confirmation. |
| Wait, cancellation and termination | Existing release/transport-wait/wake/FIFO-readmission boundaries, original `cpu.terminate` samples; timeout/dead/reset branches, real close/error entry if reached; parent-owned stop request and actual process exit. No cancellation or timeout is deliberately injected. |

Guard observations preserve single evaluation and original short-circuit
decoding. Diagnostic return values are never used to authorize Ready or alter
native success. The only helper returning a value passes through the evaluated
original guard boolean. No extra guest-memory validation, callback, native
message or ACK is constructed.

Identity is `(trial, endpoint label, PID, socket object/generation, invocation,
local sequence)`. **Native machine is unknown/null**: neutral registration
before Create/Join has not established an EA machine. Index2 is not invented
as machine2. The C++ record retains actual runtime thread IDs, not guessed
HOST/CLIENT execution roles. Reused numeric WebSocket handles are disambiguated
by JS object ID and C++ generation.

JS uses local monotonic `process.hrtime.bigint` milliseconds; the existing
setter tracer has its own local origin. C++ uses SDK `emscripten_get_now`:
the inspected generated JS implements `performance.timeOrigin + performance.now`.
Its large epoch-like values are not wall-clock event timestamps. Relative
durations are local, with thread identity retained. No origin is presumed
shared between processes or observer clocks. Cross-layer correspondence uses
the synchronous SDK call and socket/generation, not a global timestamp sort.
C++ record reservation order across threads does not by itself prove an
arbitrary happens-before relation; Ready publication/observation is protected
by the existing transport mutex.

## Fixed campaign and complete results

`scripts/run-net4e6b-ready.cjs` writes its plan before starting:12 alternating
pairs, at most24 trials, N=4/C, and stop on first failure. Every directory is
new and exclusive. It retains all child stdout/stderr without trimming and
records original wire events, relay observations, bootstrap milestones and
owned process termination. It preserves the existing20-second controller
deadline as a failure bound, not a new synchronization timer. The original
runtime10-second deadline is untouched. No native command is issued, and IPC
marker arrival never gates execution relative to stdout: those channels have
independent delivery order.

| Pair | Original trial | C++ diagnostic trial | Result |
| --- | --- | --- | --- |
|1|01|02|Both pass,4 processes each|
|2|03|04|Both pass,4 processes each|
|3|05|06|Both pass,4 processes each|
|4|07|08|Both pass,4 processes each|
|5|09|10|Both pass,4 processes each|
|6|11|12|Both pass,4 processes each|
|7|13|14|Both pass,4 processes each|
|8|15|16|Both pass,4 processes each|
|9|17|18|Both pass,4 processes each|
|10|19|20|Both pass,4 processes each|
|11|21|22|Both pass,4 processes each|
|12|23|24|Both pass,4 processes each|

Aggregate results, independently checked by `scripts/analyze-net4e6b-ready.py`:

- 96 processes have armed diagnostics, real harness Ready and recorded exit.
- 192 actual Ready events have installed handlers and matching SDK calls/returns.
  Message-handler installation precedes observed arrival by0.575–5.445ms in
  these instrumented runs. These intervals are not timing guarantees.
- 96 C++-instrumented Ready messages pass the real guards, enter the transport,
  publish ready1/dead0 and a new revision, and are observed by startup before
  successful return. No Ready is consumed by role-control handling.
- 49 release/wait/wake/readmission paths are observed, with matching boundary
  counts and no sampled cancellation. Other registrations can observe Ready
  before waiting. These are original waits, not inserted synchronization.
- Zero JS drops, C++ drops, incomplete C++ records, captured guard rejections,
  native timeouts, dead/close/error callbacks or missing coverage files.
- Every process is intentionally stopped with owned SIGTERM after its trial;
  recorded exit143 is test termination, not a native bootstrap failure.

There are no failing trials to omit. `results.json` preserves all24 results;
each `NN-original`/`NN-cpp` directory retains process specs, `events.json`, raw
stdout/stderr, unchanged setter traces and captures. `summary.json` and
`chronology.json` correlate every lifecycle. The analyzer also retains partial
paths if a future trial fails; missing messages/returns are not filled in.

### Representative positive chronology

Trial02, instance `N4D2BH0`, PID78770, generation1:

| Local boundary | Observation |
| --- | --- |
| SDK table call / return |263.977792 /264.218667ms on the new JS observer clock|
| C++ message entry |Local relative0ms; actual socket matches current socket|
| Socket guard |+0.000488ms, accepted|
| Decode guard |+0.001465ms; binary24-byte message, decoded opcode8|
| Original publication |+0.003174ms, ready1/dead0, revision incremented|
| Startup observes Ready |+0.106689ms on its recorded runtime thread|
| Successful original startup path |+0.136719ms|

These tiny intervals are inclusive instrumented observations, not calibrated
CPU timings. Their numeric precision is not an accuracy claim. The saved
sequence/thread/mutex evidence establishes the local path; no cross-process
latency is inferred.

## Comparison with the original failure

The original failed `N4D2BH2` saw genuine Ready at controller receipt3463.282083ms,
but no runtime op8 audit and subsequently a real startup timeout. Its SDK
installation/invocation, actual C++ guard outcomes, publication and wait-state
trace were absent. No new record can be retroactively attached to that process.

In the new campaign, every observed Ready has a handler and progresses through
the available boundaries. Thus the earliest **historically missing** boundary
remains SDK handling after the independent JS listener; there is no newly
observed **failing** boundary. Installing open before message remains a plausible
initialization-order hypothesis, not a demonstrated cause. Socket-identity,
decode, lifecycle/reset, delayed dispatch or termination hypotheses are not
eliminated by these positive traces. No evidence points causally to CLIENT1,
FIFO, Continue or the EA protocol.

The campaign deliberately does not force event order, delay installation,
inject cancellation, fabricate Ready or keep running until a desired outcome.
It has reached its predeclared bound and stops. Passive observation/recompilation
can perturb timing; zero failures in these trials neither proves absence nor
provides a reliable failure-rate estimate. Negative guard, malformed-message,
native cancellation and hard-main-thread-hang paths were not exercised. If a
future process cannot service its exit handler, its C++ buffer may not flush;
the controller/independent trace remains separate evidence and incomplete
coverage must be reported rather than called a causal capture.

## Tests, reproduction and publication gate

Performed:

1. Separate CPU/WASM diagnostic compile/link against the existing core. Existing
   pthread/growing-memory SDK warning remains; no tools were installed.
2. `tests/test_net4e6b_ready.py`: input/output hashes, reversible guest overlay,
   exact stream publication overlay, original callback/proxy counts and handler
   setup order. This tests provenance, not race absence.
3. Existing `tests/net4e6a_ready_trace.cjs` and JS syntax checks pass unchanged.
4. The fixed campaign and complete correlation checks above pass. This is not
   a rerun of the full network matrix, loaded-world Continue or GPU acceptance.
5. Preservation hashes/diff checks; no existing production or graphical source
   is changed. No claim of newly executing a GPU or Safari regression is made.

Commands, using new ignored output names when reproducing:

```sh
export PYTHONDONTWRITEBYTECODE=1
local/modern-tools-py313/bin/python scripts/prepare-net4e6b-ready.py local/net4e6b-source-NEW
source ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache" EM_PORTS="$PWD/local/emscripten-ports"
emcmake cmake -S experiments/net4e6b -B build/net4e6b-ready-NEW -G Ninja \
  -DNET4E6B_OVERLAY="$PWD/local/net4e6b-source-NEW"
cmake --build build/net4e6b-ready-NEW --parallel 2
```

The campaign currently pins the tested diagnostic path `build/net4e6b-ready-v1`
and original baseline path. Its executed command was:

```sh
node scripts/run-net4e6b-ready.cjs local/net4e6b-review-v1/campaign 12
local/modern-tools-py313/bin/python scripts/analyze-net4e6b-ready.py local/net4e6b-review-v1/campaign
```

A new capture must use a fresh campaign directory; do not overwrite this one.
No continued success-search campaign or manual race is requested by this report.

**Publication decision: blocked.** A failed lifecycle with correlated boundaries
or a faithful deterministic reproduction is still missing. Once it identifies
the failing decision, any corrective change needs its own causal/negative checks
and the interrupted full network matrix must be completed with original failures
retained. These24 successes do not grant an exception. NET-4E6's game build
remains unserved; no URL is supplied or staged.

## Files and preservation

New files only:

- `experiments/net4e6b/{CMakeLists.txt,trace.h,capture.cjs}`.
- `scripts/{prepare-net4e6b-ready.py,run-net4e6b-ready.cjs,analyze-net4e6b-ready.py}`.
- `tests/test_net4e6b_ready.py` and this report.

Private generated sources, diagnostics, binaries and logs stay ignored under
the new local/build directories. All pre-existing sources, old captures, old
executables, admissions, graphics, FIFO, physics, clocks, persistent storage and
saved data are preserved. The114 protected artifacts, eight unrelated files,
all970 pre-existing nonignored files and10 additional E2B/E4 artifacts have
zero hash mismatches; protected D3/D4B previews also match. `git diff --check`
passes; branch `port-web`, HEAD `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`,
unchanged. No cleanup,
staging, commit, push, multiplayer Safari run or NET-4E6 publication occurs.
