# NET-4E6 — Experimental CLIENT1 admission for N>2

## Status: implemented, publication blocked by a regression

The CLIENT1-only implementation compiles and its accessible guard, component,
CPU, launcher, persistence and GPU checks pass. **No preview is published.**
The network regression matrix stopped at its ninth case: an unchanged legacy
NET-4D2B N=4 process timed out during relay registration/bootstrap, before
Create/Join/Start. Its JavaScript listener observed the actual relay Ready,
but its runtime did not reach transport readiness. The missing delivery or
acceptance boundary is not yet explained; a successful rerun would not explain
this failure. No retry, timeout increase, readiness workaround or success
fallback is introduced.

Local compiled identifier, **not served**:
`nfs3-net4e6-client1-preview-20261114T212558Z`.
Build/profile: `build/web-net4e6-v1` /
`build/net4e6-client1-profile-v1`. There is **no new HTTP URL**. The corresponding
folder beneath the preview server does not exist, and the staging command was
not run. Existing previews remain available and unchanged.

The harness still does **not** reproduce the complete loaded-world pause/
Continue cycle. No actual N>2 CLIENT1 callback/reply/return, HOST1 acceptance,
complete Continue, or new multiplayer Safari result is claimed.

References: [NET-4E5](net4e5-continue-phase1-audit.md),
[NET-4E4](net4e4-host9-continue-admission.md),
[NET-4E2B](net4e2b-runtime8-safari-experiment.md),
[NET-4D5B](net4d5b-loading-vm-admission.md), and
[historical Ready diagnosis](net4d5b-ready-stabilization.md).

## Verified native scope

The pinned Modern executable remains SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Fresh verification compares1030 instruction-byte records in12 whole functions
against that PE. The profile tests additionally check these exact encodings:

```text
4c59f7  ba01000000    mov edx,1
4c5a02  e8f97df6ff    call 42d800
4c5a07  b814000000    mov eax,20
4c5a0c  e8ff0ffeff    call 4a6a10
4c5a11                original following PC
```

This is the CLIENT Continue9 successor in original `sub_4c5720`. The CLIENT
branch first requires request9, runs `(20,9)` at `4c59f0`, returns at `4c59f5`,
clears `56010c`, runs the original reset, then enters `(20,1)`. The reset's
original helpers preserve EDX. The exact caller, register arguments and
ordering were demonstrated in the NET-4E5 Safari logs; phase1 here is not
startup readiness1 or a Runtime8 input cursor.

`scripts/prepare-net4e6-profile.py` applies an opt-in, reversible overlay to
the verified NET-4E4 profile. Only the CLIENT1 scope changes:

```text
net1::BarrierCallScope(...,4c5a0c,Continue)
    → net4e6::Scope(...,4c5a0c)
```

That wrapper embeds the original stable Continue scope. The two existing
pending hooks dispatch through E6, then delegate to the unchanged E4 layer
outside the new scope; N=2 always delegates. HOST1 and CLIENT9 retain their
original scopes. HOST9 remains the same E4 scope and Runtime8 the same E2B
scope. Native instruction records are identical and stripping the overlay
recovers the input exactly. Generated C++ is never edited manually.

Two passive points are added immediately before and after original reset
CALL `4c5a02`, with the following point at `4c5a07`. They observe execution;
they neither invoke nor bypass that reset.

## Explicit native predecessor and guards

The new host-side provenance record is thread-local and contains app/CPU/FS,
owner thread, caller frame/stack, native membership, and an observation epoch
advanced by the original native pause-activation checkpoint. That epoch is
**diagnostic metadata**, not an EA state, native clock, ACK or game flag.

The record is armed only at actual original CLIENT9 CALL `4c59f0` with
EAX20/EDX9. It observes original9 request consumption, original reply CALL,
native epilogue and actual return `4c59f5`. It then observes entry/return of
the original reset with the expected caller frame/stack and EDX1. The CLIENT1
scope consumes those facts and requires all of them from this invocation and
pause observation. There is no synthetic return address, forged predecessor
execution, global last-phase authorization or readiness-epoch substitution.

| Guard | Required condition |
| --- | --- |
| Exact invocation | `4c5a0c`, EAX20/EDX1, native CLIENT, count3..8. |
| Context | Same app/CPU/FS/main thread and original barrier frame; matching current embedded Continue scope; no nested/reentrant context, active E4/E2B scope or translated termination. Invalid context is refused before context-dependent guest reads. |
| Native predecessor | Same original CLIENT9 consume/reply/epilogue/return and completed reset, same observed pause and membership. Missing or stale predecessor refuses admission. |
| Role / PC | CLIENT only, pending PC `4a6b87`. HOST and `4a6ab0` gain nothing. |
| Session | TCP provider2, session3, Client-Server1, cancellation0, original multiplayer mode (`6fd3b0>1`, signed `6fd3a0<=1`). |
| Order | Frame phase1; native pause1, input-disable1, `56010c==0`. No nonzero Runtime8 target/pending condition is borrowed. |
| Resources | Valid frozen native machine/slot mapping and mapped live original HOST connection record of108 bytes. |
| Pending | Native request word `7a229c!=1`. An already-published request is handled by the original native path without a new handoff. |
| VM | Actual owner/main entry, recursive depth exactly1, real queued contenders and a successful nonblocking metadata sample. Otherwise refuse. |

The mechanism is the unchanged
`net1::barriers::detail::handoff`: existing graphics retirement via
`unlockContext`, controlled outer release and FIFO readmission via
`lockContext`. No new mutex, scheduling algorithm, sleep, pacing or timer is
introduced. Architectural CPU and seven original frame words are checked
across release, allowing the existing translated termination semantics. No
guest reference survives the boundary; native callback changes to memory and
cancellation remain visible. The new files contain no writes to guest request,
ACK, connection, pause, clock, physics or protocol data.

In particular, HOST1 remains an observation boundary. If CLIENT1 sends its
original response but HOST cannot publish ACK1, that is evidence for a separate
audit, not permission to extend the policy here.

## Temporary diagnostics

The E4 observer and `[NET-4E4]` transitions remain unchanged. `[NET-4E6]` adds
only CLIENT1 scope entry/exit, bounded release requests/readmissions/rejections,
original phase1 callback/publication/consumption/reply/epilogue events,
CLIENT1's actual following PC, native pause clear, and passive per-peer HOST
ACK1 publication/consumption. These HOST observations grant no admission.

Each event identifies build, native machine/count/role, peer and original
connection address, native PC, guest/host thread and FS, VM metadata validity,
owner/entry/depth/contenders/hold, request, pause/input flags, native clock,
cancellation and observation epoch. `client1Scope` says whether the current
thread has that scope; `predecessorVerified` applies to that scope, not to a
receiver callback on another thread. A false value without a current scope
does not mean an invalid network callback.

The new snapshot field `net4e6` includes exact aggregate calls/exits/handoffs,
rejection counts, phase1 observations and per-peer ACK1 counters. Publication
reuses the existing mutex with try-lock only, console cap64 and recent cap128;
losses are counted explicitly. At most two handoff pairs and the first rejection
of each kind are printed per scope. No frame, draw or spin-iteration logging is
added, and Download retains its existing coherent nonblocking snapshot path.

A reply CALL precedes its return; a common epilogue or scope exit alone does
not establish successful resumption. Existing timeout/inactive/cancel counters,
actual following PCs, transport consumption and native pause/world/presentation
milestones are still required. VM durations overlap; no CPU/GPU or calibrated
cross-instance latency claim is made from them.

## Tests and exact coverage

Private evidence: `local/net4e6-review-v1/`.

| Verification | Result | Actual coverage |
| --- | --- | --- |
| Full game/API CPU/WASM compilation and link | Pass | New default-OFF profile, separate Release build; no tools installed. |
| New guard/provenance tests |527 checks pass| Positive/negative scalar role/caller/count/phase/timeout/order/pending facts, all predecessor subsets, identity/context/stale-epoch comparisons and11 rejection dimensions. Models only: no guest data/ACK writes or native Continue replay. |
| New profile tests |5/5 pass| Reversible single-scope overlay, identical instruction encodings, pinned CALL/reset bytes, unchanged prior policies/renderer, bounds and N=2 delegation. |
| E4 / E2B / D5B Python regressions |5/5 +4/4 +4/4 pass| Includes reviewing72 existing D5B component results; not72 fresh executions. |
| Current-layer native fallback |N=2,3,4,8 pass| Fresh compiled fixture executes original frontend Start/readiness and input5/6. Original native exchanges complete; E6 calls/exits/handoffs stay0 in8/12/16/32 observed snapshots respectively. Not a pause/Continue test. |
| Current-build CPU/WASM APIs |13/13 pass| VM/FIFO, pause input, Glide3 ownership/threads, NET1, roles/lobby, textures/Fog/video/config, protection/range checks and Modern API. |
| JS transport/launcher/storage/Download |11/11 pass| Isolated/synthetic storage namespaces only, multipeer routing and existing export behavior. No user database accessed. |
| Existing Safari GPU probes |7/7 pass| Contracts, driver, fixture, pattern, video modes, serialized state and Draw sampling. Existing exact full RGBA/state/resource/counter equivalence is preserved in the synthetic comparison. Not an E6 live-game/handoff pixel comparison. |
| Planned33 network/readiness regressions |**8 pass,1 fails,24 not run**| Stopped at the first failure; see below. Not a green matrix. |
| Packed native resources |3/3 match| Actual package offsets/sizes/hashes for `voodoo2a.dll`, `glide3x.dll`, `thrash.ini`, identical to accepted E4 resources. |

Fixture/harness: `build/net4e6-fallback-fixture-v1` /
`build/net4e6-fallback-harness-v1`. The native component does not construct a
graphical world or force a paused state to enter Continue. Its known bootstrap
limit remains; the user explicitly requested that this distinction be retained.
N=2 tests cover unchanged fallback and existing native startup/input behavior,
not a new complete two-Safari Continue acceptance of this unpublished build.
The legacy paired Continue part of the interrupted33-case matrix was not run.

### Failed regression: actual Ready delivery gap

Case9: `baseline-n4-C`, existing binary
`build/net4d2b-harness-v3/net4d2b_race.js`, affected child `N4D2BH2`.
This old binary does not execute E6. Its first two processes bootstrap;
the third completes original frontend resource/catalog setup but never emits
`NET4D1-READY`. It logs `relay startup timeout; no Winsock success`; the
controller subsequently reports `Native bootstrap timeout N4D2BH2`.

The saved controller wire trace records its actual Hello (relay opcode1) at
3462.996 ms and actual received Ready (relay opcode8) at3463.282 ms. It records
no `[net1-event] op=8` processing audit for that child. The controller's native
command timeline is empty: no Create/Join/Start, Loading, pause or Continue
was reached. This Ready is relay registration, **not EA Runtime8, ACK1, lobby
Ready or either native readiness barrier**.

The failure is therefore bounded to the JavaScript-observed WebSocket message
through SDK dispatch/C++ acceptance and publication/observation of transport
readiness. The log does not record SDK handler installation/invocation or
C++ callback entry before its socket-identity/decode early returns. It cannot
distinguish an installation-order race, missing SDK invocation or runtime
rejection. A matching historical failure class exists in NET-4D5B-R; the same
underlying cause is **not** established. There is no causal execution of new
CLIENT1 admission here, but this does not justify discarding the failed test.

Failure evidence is retained in `network/first-failure.json`,
`network/baseline-n4-C/{result,timeline}.json` and all three child logs;
`network-validation-status.json` explicitly records8/9 and24 unrun cases.
No repeat was used to replace the failure with a success. Independent CPU,
component, storage and GPU tests were completed separately; their successes
do not clear this publication gate.

The minimum next readiness investigation must correlate actual Ready arrival,
SDK handler installation/invocation, C++ callback entry and event/current socket
IDs, decoding, transport.ready/revision publication and startup observation in
a failing run, using bounded passive evidence. It requires separate scope:
no readiness behavior was changed in this CLIENT1 task.

## Resource/build limitations

The packed Modern driver `drivers/nglide/voodoo2a.dll` remains69120 bytes,
SHA-256 `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
The companion `glide3x.dll` and `thrash.ini` hashes also match E4 exactly.
No new game-startup or DLL-binding Safari run is claimed: only existing
isolated GPU probes were executed. No HTTP artifact validation is claimed
for an unpublished folder.

Existing SDK `mprotect`, pthread/growing-memory and large-package warnings
remain; no protection emulation, synchronization relaxation or buffer expansion
was introduced. Renderer/FIFO/native clock sources and graphics settings remain
byte-identical. There is no performance, full-race, Windows-parity or complete
Continue claim from these component tests.

## Changed files and preservation

Existing integration points only:

- `CMakeLists.txt`: default-OFF `NFS_NET4E6_CLIENT1`, unchanged E4 prerequisite,
  verified new overlay and compile definition.
- `cmake/Web.cmake`: experimental MEMFS/instructions notice for future staging.
- `experiments/net1/guest.cpp`: opt-in E6 include/snapshot/banner; existing E4
  banner retained and shared handoff/readiness behavior unchanged.
- `scripts/stage-glide3-game-preview.py`: E6 provenance support; not executed
  to publish this build.

New files:

- `experiments/net4e6/{context,admission,trace,observe}.h`, `CMakeLists.txt`.
- `scripts/prepare-net4e6-profile.py`, `prepare-net4e6-fixture.py`,
  `run-net4e6-loading.cjs`.
- `tests/net4e6_guards.cpp`, `net4e6_loading.cpp`, `test_net4e6_profile.py`.
- This report.

Pre-existing work is retained. Of955 pre-existing nonignored files, only the
four integration files above changed. The114 protected artifacts, eight
unrelated files and10 additional served E2B/E4 artifacts have no hash/size
mismatches. Results are in `integrity.json` and `prior-preview-integrity.json`
under the ignored review directory. `git diff --check` passes; branch remains
`port-web`, HEAD `2aebc32`. Stable profiles, user databases and saves are not
used as writable fixtures. No cleanup, staging, commit, push, relay change or
multiplayer Safari execution occurs. The local build is retained for review;
it is not promoted.

## Deferred three-Safari acceptance

**Do not request another manual race on an unchanged preview to validate this
unpublished code.** Once the readiness failure is explained and the release
gate passes, a separately published MEMFS preview must retain relay8004,
automatic roles and the following single-session procedure:

1. HOST and two CLIENTS enter the original race.
2. Esc on HOST; verify the original pause on all three.
3. Continue; verify whether all three resume. If they do, repeat Esc→Continue.
4. Download all three complete logs before reloading, including any blocked
   endpoint. No marker, console or full race is required.

Inspect real CLIENT1 predecessor verification, handoffs, original request1
callback/publication/consumption/reply/return, then mapped HOST RX/queue growth,
ACK1 callback/publication/consumption and each actual native continuation.
If CLIENT1 completes but HOST1 remains blocked, stop at that exact boundary
and audit the new evidence before adding any HOST1 admission. Complete Continue
requires original pause clear, clocks/world and fresh presentation progress at
all three endpoints; CLIENT1 return alone is insufficient.
