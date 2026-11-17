# NET-4E4 — Experimental HOST9 admission for N>2

## Status and acceptance boundary

**Implementation and reachable regressions pass; experimental preview ready.**
Only HOST Continue9 gains N>2 VM admission. CLIENT9, CLIENT1, HOST1, Runtime8,
Loading and the stable two-machine policy are unchanged. Continue1 remains
pending real validation; completing HOST9 is not completion of Continue.

Build: `nfs3-net4e4-host9-preview-20261114T204832Z`.

URL, identical for all three Safari instances, without `netRole`:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e4-host9-preview-20261114T204832Z/nfs3hp.html>

Relay: `ws://127.0.0.1:8004/net1`, existing experimental three-endpoint service.
Private temporary MEMFS only; no IndexedDB mount, import, save migration or
fabricated `config.dat`. Roles still follow original Create Game / Join Game.

The agent ran GPU probes and a single ordinary game startup, **not a
multiplayer Safari session, pause or race**. The user's three-Safari execution
must establish original HOST ACK9 processing, return and the first following
wait. No success is claimed from a responsive canvas or a scope exit alone.

References: [NET-4E3](net4e3-n-player-continue-audit.md),
[NET-4E2B](net4e2b-runtime8-safari-experiment.md),
[NET-4D5B](net4d5b-loading-vm-admission.md), and
[NET-2M](net2m-continue-admission.md).

## Original contract and exact change

The pinned Modern executable retains SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The new executable test checks its hash and exact native sequence:

```text
4c5883  ba09000000    mov edx,9
4c5888  b814000000    mov eax,20
4c588d  e87e11feff    call 4a6a10
4c5892                original continuation
```

This is HOST action1 in `sub_4c5720`, selected by the original role/action
branches audited in NET-4E3. Timeout20/phase9 are register arguments; ECX is
neither a Loading machine index nor Runtime8's input target. The original HOST
broadcast precedes its sequential per-machine ACK waits. Admission is at
`4a6ab0`, using the **actual ESI peer** and original connection pointer, gate
and ACK word. Nothing is admitted just because phase9 or that PC matches.

`scripts/prepare-net4e4-profile.py` creates a reversible overlay on the verified
NET-4E2B profile. It replaces exactly one existing typed Continue scope:

```text
net1::BarrierCallScope(...,4c588d,Continue)
    → net4e4::Scope(...,4c588d)
```

The new scope embeds that same stable `BarrierCallScope`. The two existing
pending hooks dispatch through the new layer, which delegates to unchanged
NET-4E2B unless a new HOST9 scope is active. N=2 always delegates, including
when that wrapper is active. Original CLIENT9 and both Continue1 scopes retain
their original types. The Runtime8 scope and all previous policy sources are
byte-identical. Removing this overlay reproduces its input sources exactly;
all native instruction-byte records are identical.

Generated overlay: `build/net4e4-host9-profile-v2`.
Game build: `build/web-net4e4-v1`. Earlier generated directories and all served
previews are retained. Generated C++ is not edited manually.

### Admission guards

| Guard | Exact requirement |
| --- | --- |
| Invocation | Explicit scope at `4c588d`, original EAX20/EDX9, HOST, native count3..8. No stack return-address inference. |
| Context | Same app, CPU object, FS, SDL thread and original barrier frame; correct current embedded Continue scope, no nested scope, Runtime8 scope, handoff reentry or translated termination. Bound original main app/FS/thread. Invalid context is rejected before context-dependent guest-memory reads. |
| Session | TCP provider2, EA session3, Client-Server topology1, cancellation0; original multiplayer mode `6fd3b0>1`, signed `6fd3a0<=1`. |
| Native order | Frame `[EBP-4]==9`; original pause `7d36a0==1` and input-disable `560108==1`. No nonzero Runtime8 coordination/target requirement: those values have already cleared naturally. |
| Membership | Current native machine/slot mapping matches the invocation's frozen valid mapping. No stale or duplicate slots. |
| Connections | ESI in1..N−1; exactly N−1 live native108-byte records; mapped peer records unique, aligned, in-range and live. |
| Pending | Gate `[7a22ca+2*ESI]==0` and ACK `[7a22ba+2*ESI]!=9`. A satisfied/gated peer is left to original consumption/loop progression. |
| VM | Actual current owner, original main entry, recursive depth exactly1, real queued contenders, successful nonblocking metadata sample. Otherwise no release. |

The new layer invokes the existing unchanged
`net1::barriers::detail::handoff`: safe graphics retirement via `unlockContext`,
outer VM release and FIFO readmission via `lockContext`. It neither alters FIFO
nor drops partial recursive ownership. Architectural CPU state and seven native
frame words are checked before/after the handoff, with the existing translated
termination semantics preserved. No guest reference is retained across release.

There are no writes to requests, ACKs, packets, native connection records,
clocks, pause flags or physics. Original callback changes to guest memory remain
visible after readmission. ACK uniqueness/ordering is supplied by the original
receive/callback/slot-consumption flow, not a new deduplication filter. Its
actual phase9 execution for N>2 still needs Safari evidence.

## Temporary observations

Prefix `[NET-4E4]`, plus the unchanged NET-4E2B, native transition, transport,
pause, race-clock and graphics aggregates. New event histories use the existing
publication mutex with try-lock only, console cap96 and recent cap192; drops
are explicit. A first-wait marker is checked using thread-local state, avoiding
full diagnostics on every spin. Handoffs print at most twice per peer/scope;
exact aggregate counters survive suppression.

Each event includes real build ID, local sequence/measurement timestamp,
native machine/count/HOST flag, slot/connection mapping, peer, PC/phase,
guest and host threads, VM metadata validity/owner/entry/depth/contenders/hold,
registers, native clock, cancellation, request and native pause/input flags.
The snapshot field `net4e4` adds HOST9 calls/exits/handoffs/native epilogues,
rejection reasons, per-peer ACK9 publications/consumptions and separate passive
phase9/1 callback/request/reply/epilogue counts.

Events identify HOST9 entry/release request/readmission/scope exit, original
type4 callback entry/exit, ACK publication/consumption, CLIENT request
publication/consumption, original reply CALL, all four Continue CALL/following
PCs, first wait and native pause clear. Phase1 events authorize **no** handoff.
First-wait observation alone is not proof of an indefinitely blocked loop;
periodic native/VM/transport samples establish whether progress stops.

Counter/event semantics remain explicit: a reply CALL is before send returns;
`4a6c38` is the common epilogue and may follow exceptional exits; scope exit
alone is not ACK success. Check original publication/consumption, return PC,
cancel/timeout/inactive counters together. Connection addresses are not socket
numbers. `vmSampled=false` is not owner0; overlapping waits/holds are not summed.
Clocks are per-instance measurements, not calibrated cross-Safari latency.
Download uses the existing coherent periodic snapshots; no synchronous guest
call, new VM wait or persistence action is added.

## Verification and actual limits

Private evidence: `local/net4e4-review-v1/`. No private browser logs are staged
with the preview or included in documentation.

| Check | Result | Scope / limitation |
| --- | --- | --- |
| Complete game/API CPU/WASM compilation and link | Pass | Final verified HOST9 overlay, Release, installed SDK; no new tools. |
| New guard contracts |430 checks pass| Positive/negative scalar caller/count/role/phase/timeout/pending/order/membership facts and each of11 rejection dimensions. These are contract models, **not native HOST9 execution**. |
| New profile tests |5/5 pass| Reversible transformation, unchanged native instruction records, exact PE CALL bytes/hash, only one new scope, prior policy/renderer hashes and bounded diagnostics. |
| Existing E2B / D5B Python tests |4/4 +4/4 pass| Includes rechecking72 historical D5B native results, not72 fresh executions. |
| Fresh current-layer fallback components |N=2,3,4,8 pass| Original native frontend Start/readiness then input5/6, client-first. Original callbacks/ACKs complete uniquely. HOST9 calls/exits/handoffs stay0; this proves no intervention, not pause/Continue completion. |
| Network/readiness/legacy paired regressions |33/33 pass| Fresh runs of existing binaries: N=2,3,4,8 modesABC, legacy H/I/J/K/L/M/R/S and NET-3A. They do not exercise new N>2 HOST9. |
| Current-build CPU/WASM APIs |13/13 pass| FIFO/VM, pause input, Glide3 ownership/threads, NET1, roles/lobby, textures/Fog/video/config, memory protection/ranges and Modern API. |
| JS relay/launcher/storage/download |11/11 pass| Includes multipeer transport, isolated temporary/persistent profiles and Download. Synthetic storage only. |
| Safari GPU probes |7/7 pass| Existing unchanged-backend probes: contracts, driver, fixture, pattern, video modes, serialized state and Draw sampling. Exact full RGBA/state/resource/counter equivalence in the existing synthetic sampling contract; not an N-player game comparison. |
| HTTP served artifact verification |5/5 pass| Complete HTML/JS/WASM/data/symbols sizes and SHA-256 match staged manifest. |
| Actual basic single Safari startup |Pass| Own session, Start only, introduction/LFB progressed, `Running — temporary session`; no menu navigation, pause, multiplayer or race. |

Final fallback build/fixture:
`build/net4e4-fallback-harness-v2` / `build/net4e4-fallback-fixture-v2`.
Both older local test generations remain intact. The current fixture is the
existing E2B native component with only the dispatch layer replaced; no new
graphical world bootstrap or fabricated paused guest state was constructed.
Its known world/bootstrap limitation still prevents a legitimate full native
N>2 Continue test there. The final scalar guard tests and native fallback
matrix are distinguished from that missing acceptance, as in NET-4E2B.

The first network-run invocation lacked Node in PATH and executed no test;
using the installed emsdk environment resolved it. One Modern API invocation
looked for its `.data` in repository cwd; executing from its build directory
passed. Initial invocation evidence is retained separately from final results.
No functional regression failure was bypassed. Historical Ready intermittence
did not recur in these33 cases; its cause is not declared fixed. Existing SDK
`mprotect`, pthread/growing-memory and large-package warnings remain documented
limitations, not newly emulated success or changes to synchronization.

The packed native resources were verified at their actual package offsets:

- `drivers/nglide/voodoo2a.dll`:69120 bytes, SHA-256
  `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
- `drivers/nglide/glide3x.dll`:1425408 bytes, SHA-256
  `87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6`.
- `drivers/nglide/thrash.ini`:166 bytes, SHA-256
  `e2c4e128a3c9dd7fb6cddf10a83e29613f70c392e8b938eac0577a66ff98022c`.

Real startup bound `drivers\nglide\voodoo2a.dll` to
`modern_glide3_thrash.dll` and created the context with `alpha=false`.
The intro canvas was640×480 as requested by that native phase; this is not a
new race resolution/performance test. No claim of race-speed or visual parity
is made from these startup/probe results.

## Files and preservation

Existing integration files changed for this task only:

- `CMakeLists.txt`: default-OFF `NFS_NET4E4_HOST9`, E2B prerequisite, verified
  separate profile and opt-in compile definition.
- `cmake/Web.cmake`: explicit experimental MEMFS/instructions notice.
- `experiments/net1/guest.cpp`: conditional E4 observer include, bounded snapshot
  composition and build banner. The shared handoff body is unchanged.
- `scripts/stage-glide3-game-preview.py`: E4 profile/source provenance.

New files:

- `experiments/net4e4/admission.h`, `trace.h`, `observe.h`, `CMakeLists.txt`.
- `scripts/prepare-net4e4-profile.py`, `prepare-net4e4-fixture.py`,
  `run-net4e4-loading.cjs`.
- `tests/net4e4_guards.cpp`, `net4e4_loading.cpp`, `test_net4e4_profile.py`.
- This report.

Fingerprint checks of943 pre-existing nonignored files find changes only in
the four allowed integration files above. Prior VM/FIFO, D5B, E2B, renderer,
physics and clock sources are unchanged. The114 protected artifacts and eight
unrelated files have zero mismatches; additional checked D3/D4B artifacts and
the served E2B preview retain their recorded hashes/sizes. No stable preview,
principal URL, save, database or relay is modified. Branch `port-web`, HEAD
`2aebc32`; no staging, cleanup, commit or push.

## One three-Safari acceptance

1. End previous multiplayer test sessions. Open the exact URL above in three
   Safari instances, with no `netRole`. Create one original TCP/IP Client-Server
   game and join two CLIENTS using host address `10.0.0.1` and relay8004.
2. Start the race. Press Esc once on HOST; confirm the original pause is visible
   on all three, then select Continue.
3. Download all three complete logs **before reloading or closing**, whether
   they resume or block. Retain all three files; native `machine`/role resolves
   identity, not download suffixes. No console, marker or full race is required.

Acceptance to inspect first: original callback9 from peer1 and peer2, each ACK9
published/consumed once, HOST9 native epilogue and `4c5892` return; then original
HOST1 call/broadcast and each endpoint's actual next callback/wait/return.
If phase1 blocks, preserve its exact PC, arguments, owner/depth/contenders,
request/ACK and queued-byte evidence for a **separate audit**. Do not extend
HOST1/CLIENT1 or any other admission during this implementation. Continue is
accepted only after all three native resume paths, clocks/world and fresh
presentations progress in a real session; that result is not yet available.
