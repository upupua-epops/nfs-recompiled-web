# NET-4E8 — Experimental HOST1 Continue admission

## Decision

**HOST1-only implementation and independent regressions pass, but no playable
preview is published.** The original network gate stopped on case12/33:
`baseline-n8-C`, `Native bootstrap timeout N4D2BH7`. Cases1–11 passed;
cases13–33 were not executed. The failed case, all eight endpoint logs,
controller output, wire timeline, passive Ready traces, binary identities and
exit1 remain preserved. It was not replaced with a successful rerun.

The failing executable is the unchanged NET-4D2B baseline, not the HOST1
candidate. Its trace captures Ready arriving before installation of the
WebSocket message handler. No Ready workaround, reordering or retry is added
here. Publication remains blocked even though the other checks pass.

References: [causal HOST1 audit](net4e7-host1-continue-audit.md),
[HOST9](net4e4-host9-continue-admission.md),
[CLIENT1](net4e6-client1-continue-admission.md),
[original matrix](net4e6c-network-matrix-preview.md).
Private reproducibility evidence is in ignored `local/net4e8-review-v1/`.

## Exact implementation boundary

The new opt-in layer is `experiments/net4e8/`. It delegates to the unchanged
CLIENT1/HOST9/Runtime8/Loading/stable policies whenever no HOST1 scope is active
and explicitly delegates N=2. Those policies and the shared handoff/FIFO
implementation are unchanged.

The reversible generator `scripts/prepare-net4e8-profile.py` overlays the
verified E6 profile in a new ignored directory. It replaces exactly one typed
scope: `4c58af → sub_4a6a10(20,1)`, original HOST Continue action1. It redirects
the two pending-wait hooks through the new delegating layer and adds observation
at original reset entry/return `4c58a5/4c58aa`. Original instruction encodings,
translation operations and all other callsite scopes are preserved. It never
reads an x86 return address from guest memory or edits generated C++ by hand.

The native bytes rechecked in the pinned PE are:

- `4c5883`: EDX9, EAX20, HOST9 CALL at `4c588d`.
- `4c5892`: actual HOST9 return; clear ECX, EDX1, reset `56010c/7d36c4`.
- `4c58a5`: original `42d800` reset; `4c58aa`: EAX20.
- `4c58af`: CALL `4a6a10`, original next instruction `4c58b4`.

PE SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The arguments are EAX/EDX register arguments, not invented stdcall parameters.

### Required guards

Every new handoff requires all of the following:

1. Typed scope for HOST, site `4c58af`, timeout20, phase1, native count3–8,
   wait PC `4a6ab0`; correct application, CPU object, FS, runtime thread and
   native frame. No nested scope, handoff reentry, termination or simultaneous
   CLIENT1/HOST9/Runtime8 scope.
2. A predecessor observed through the **original** HOST9 scope and epilogue
   (`ESI == native count`), actual return `4c5892`, reset entry `4c58a5` and
   return `4c58aa`, with original EDX1 and cleared reset fields. Application,
   CPU, FS, thread, outer frame, stack, pause observation and frozen membership
   must match. The predecessor is consumed once. Diagnostic counters are not
   substituted for native state; HOST9 is not assumed to return BOOL1.
3. Original TCP provider2, session3, Client-Server1, multiplayer mode,
   cancellation0; native phase frame1, pause1, input-disable1, control0.
4. Unchanged valid native membership, local HOST0, actual ESI peer1..N−1,
   distinct mapped108-byte connection records and live-connection count.
   That peer's gate must be0 and ACK word must differ from1.
5. Successful nonblocking VM metadata sample, actual current owner/main entry,
   recursive depth exactly1, and real queued contenders.

Only the existing `net1::barriers::detail::handoff` performs graphics retirement,
outer release and FIFO readmission. The new scope asserts architectural CPU and
seven original frame words remain equal across a handoff; legitimate runtime
termination remains observable. No native ACK, request, clock, pause state,
packet, resource or register is written by this policy.

The guards are fail-closed. N=2 remains on its existing admission path; a peer
or pause change invalidates provenance rather than permitting a wider handoff.

## Diagnostics

`[NET-4E8]` adds bounded HOST1 entry, rejection, release/readmission, scope exit
and actual native `4c58b4` return. At most two release/readmission pairs per peer
are logged, plus first rejection reasons per scope. Console output is capped
at64 events and the downloadable ring retains128. Publication and VM metadata
use nonblocking locks; drops are explicit. There are no per-frame/draw traces.

Existing `[NET-4E2B]`, `[NET-4E4]`, `[NET-4E6]` and native world markers remain.
E6 remains the source of per-peer ACK1 publication/consumption counters; E8 does
not count the same callback as a second ACK. All original native instructions
still publish, consume and return. The actual world marker is `4c48d0`, as
corrected in NET-4E7, not an inferred function at `4c4a10`.

## Results and real coverage

| Gate | Result | Scope / limitation |
| --- | --- | --- |
| Experimental game/API compilation and link | Pass | New `build/web-net4e8-v1`, no stable build rebuilt. |
| HOST1 predicates/provenance |435 checks pass|Production predicates, N0–9, wrong roles/sites/arguments/phases, satisfied/gated ACK, all provenance subsets, stale identity/pause/thread/frame/stack and11 rejection dimensions. Scalar/identity models; not a replay of native Continue.|
| E8/E6/E4/E2B/D5B Python profile tests |5+5+5+4+4 pass|Reversible overlay, native bytes, source preservation, opt-in and fallback checks.|
| CPU/WASM/API |13/13 pass|VM/FIFO, pause input, graphics ownership/threads, NET1, automatic roles/lobby, memory protection/ranges, Modern ABI/API, configuration, video, textures and Fog.|
| JS transport/launcher/storage/Download |11/11 pass|Standard isolated tests, no real user database access.|
| Prior Runtime8/HOST9/CLIENT1 guards |556/430/527 checks pass|Retained executables; component/guard evidence, not full N-player pause execution.|
| Current native components |24/24 pass|Six independent components ×N2/3/4/8: source15+machine, redistribute23+machine, done31, scene13, config3/4, input5/6; client-first arrival. Original messages/callbacks/returns.|
| No new intervention in components |Pass|All pre/post snapshots show E8, E6 and E4 calls/exits/handoffs0. Includes N=2.|
| Resource guards |3/3 pass|Missing required DLL/INI rejected, Glide2 unaffected.|
| Compiled data package |3/3 exact|Actual preload offsets/lengths/bytes equal validated native `voodoo2a.dll`, `glide3x.dll`, `thrash.ini`.|
| Fresh synthetic GPU build and Safari execution |7/7 pass|Current E8 core, contracts/driver/fixture/pattern/video/serialized-state/draw-sampling-contract.|
| GPU image/counters |Exact RGBA pass|Retains alpha/depth/occlusion, Fog, mirror, texture replacement, LFB/finish; synthetic instrumentation contract comparison, not a full HOST1 handoff scene or Windows parity.|
| Original complete network gate |**Blocked**|11 pass, case12 fails,21 not run. No skipped/replaced failed case.|
| Game preview HTTP / Safari startup |**Not attempted**|Publication prerequisite failed. No new playable URL.|

The independent checks runner records57 successful invocations (including the
24 components); resource guards and the seven GPU modes are separate. The
existing full-world bootstrap limitation remains: no test fabricates pause or
HOST9 predecessor state to claim execution of the whole Continue cycle.
Passing guard models/components is not proof that all native ACK1 callbacks
complete under the new policy in a loaded three-player race.

### Preserved failure: exact Ready boundary

Network case12 pins the preexisting baseline:

- JS SHA-256 `6c0120fb8bfd147806be534043a9f52e67e99ce121a87ebfa4c6df9d4d6332d1`.
- WASM SHA-256 `0ebc18ca9fb84afc0fdd09b6153de4064c12d2daaf1094bcb2013d0a1a81af05`.
- `network-local/baseline-n8-C-trace/matrix-83407.json` confirms passive
  instrumentation armed before bootstrap; zero dropped events.
- The same process's `trace-83407.jsonl` records socket1 open, Ready/op8 message
  with `typeof onmessage == "object"` (no installed function), then installation
  of the message function. Ordering is local to this one process; no clocks
  from different processes are subtracted.
- The SDK trace contains open callback entry/call/return, but **no message
  callback entry or WASM call**. Ready/dead/revision remain0 in subsequent
  sampled installation states; no native Ready confirmation is invented.
- The controller identifies `Native bootstrap timeout N4D2BH7`, and that endpoint
  records `relay startup timeout; no Winsock success`. The original sequential
  bootstrap waits for each endpoint before spawning the next; seven other
  endpoint traces reach Ready, while this one does not. This is not an inferred
  machine identity in an already established EA session.
- The original guest setup registers open before message using separate SDK
  calls (`experiments/net1/guest.cpp`, `startup`). This capture demonstrates
  the gap for this failure. It does not establish the cause of every historical
  Ready failure, nor whether diagnostic/build load affects its frequency.

The minimum next investigation is the handler-registration/open race in that
bootstrap path, with the retained paired passive traces. It is outside the
HOST1-only authorization: **no registration reordering, buffering, replay,
retry, sleep, timeout change, transport or VM change is implemented**. Do not
replace this result with a green repetition or publish on the strength of GPU
successes.

Earlier environmental attempts are also retained: missing Node PATH (no child
ran); localhost `listen EPERM` before native endpoints could launch; compiler
cache/SDL paths outside the sandbox or pointed at an empty port directory; and
a tiny guard-driver warning promoted to error before C++ compiled. The eventual
build uses the existing installed SDK plus `local/emscripten-cache` and
`local/emscripten-ports`, without installing tools. The authorized local-network
execution is distinct from those environmental attempts. No functional failure
was discarded; the real baseline timeout above remains the publication stop.

## Files, artifacts and preservation

New project files:

- `experiments/net4e8/{admission,context,observe,trace}.h`: policy, native
  predecessor, delegation/return observation and bounded diagnostics.
- `experiments/net4e8/CMakeLists.txt`, `tests/net4e8_loading.cpp`,
  `scripts/prepare-net4e8-fixture.py`, `scripts/run-net4e8-loading.cjs`: isolated
  current-layer component harness.
- `scripts/prepare-net4e8-profile.py`: reversible verified game overlay.
- `tests/net4e8_guards.cpp`, `tests/test_net4e8_profile.py`: guards/provenance,
  native instructions and preservation.
- This report.

Only four preexisting files change: `CMakeLists.txt` (default-off option,
verified profile and compile define), `cmake/Web.cmake` (experimental notice),
`experiments/net1/guest.cpp` (opt-in header/snapshot/banner selection), and
`scripts/stage-glide3-game-preview.py` (HOST1 provenance in future manifests).
The stage command for the game is **not run**.

The candidate compiles as `nfs3-net4e8-host1-preview-20261115T020515Z`, but remains
unserved in `build/web-net4e8-v1`; it is **not a published preview URL**. Only a
synthetic GPU test harness was staged/executed, separately from any game.
Final policy generation is `build/net4e8-host1-profile-v2`; the first private
candidate remains retained rather than overwritten.

Fingerprint checks preserve all114 protected artifacts, eight unrelated files,
all other preexisting nonignored files, and23 additional prior preview/probe
artifacts. The four authorized plumbing files are the only preexisting source
changes. Native protocol, callbacks, FIFO/handoff implementation, renderer,
physics, clocks, five Fog levels, persistence, saves, main URL and stable
Glide2/Glide3 builds are unchanged. No cleanup, staging, commit or push.

Primary evidence: `checks.json`, `component-coverage.json`,
`network-local/{plan,results,first-failure}.json`, `ready-failure-summary.json`,
`gpu-full-results.json`, `native-resources.json`, `integrity.json`,
`additional-integrity.json`. Logs remain private ignored files, not report data.

## Acceptance still pending

There is no new manual reproduction request while the publication gate is
blocked. Once separately authorized bootstrap work and the full network gate
succeed, the intended acceptance remains: three Safari instances, original
race, Esc on HOST, Continue, movement/clocks/presentation in all three, second
Esc→Continue, then all three complete logs before reload. Genuine per-peer ACK1
publication/consumption and HOST native `4c58b4` return must accompany that
observation. No claim that Continue N>2 is resolved is made here.
