# NET-4D1 — N-VM native Start harness: measured preflight limit

## Result and stopping condition

**Partial harness, not a completed race-synchronization harness.** Independent
Node/WASM instances successfully execute native Create, Join, session refresh,
leave and rejoin for N=2,3,4,8. Calling the complete original `sub_49abd0` then
returns **0 before either readiness barrier**. No EA ACK or readiness state is
constructed to bypass this result. The NET-4C three-Safari barrier stall is **not
reproduced by this harness yet**.

The exact missing prerequisite is native frontend initialization: the harness
has native machine records but no populated/ready frontend player records or
native car catalog. This is a harness limitation, not a newly diagnosed game
failure. In accordance with NET-4D1's stopping condition, work stops here instead
of writing ready flags, copying Safari records, constructing fake menu objects,
or jumping directly to `49acb1`.

Production admission, EA protocol, graphics, physics, clocks, stable relays and
browser previews are unchanged. No NET-4D2 policy or new preview is generated.

## Architecture and provenance

Sources:

* `scripts/prepare-net4d1-fixture.py` reuses the NET-4B fixture generator with an
  optional set of whole native functions and observation PCs. The default
  NET-4B generated header remains **byte-identical** to the existing v12 fixture.
* The fixture verifies **19,064 original instruction encodings** against pinned
  Modern `nfs3.exe`, SHA-256
  `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
  It contains 431 selected native functions and 441 registered methods.
  Ten explicit boundary methods remain; the inherited MemMap allocator/free
  boundary is named, and unavailable frontend/error dependencies abort rather
  than return success. This is not an executable of the entire game.
  A separate targeted comparison verifies all **1,132 instructions in ten
  preflight/catalog/frontend-bootstrap routines**, with zero PE mismatches;
  evidence: `local/net4d1-review-v1/preflight-binary-verification.json`.
* `tests/net4d1_start.cpp` runs the actual Win32/SDL thread infrastructure,
  production Winsock adapter, original provider registration, native CPU
  detection and original clock initialization. Its only frontend inputs are
  test names and the HOST address. The existing scoped `inet_addr` ABI adapter
  is retained. The ignored PE image/BSS is private to each process.
* `experiments/net4d1/CMakeLists.txt` links the **existing unchanged** core archive
  and compiles the test executable. Header/core hashes are recorded at configure
  time; the runner verifies fixture image/header fingerprints before execution.
* `scripts/run-net4d1-start.cjs` creates one process per VM, each with independent
  memory, guest threads, FIFO VM mutex, transport and automatic role selection.
  Original native entries are Create `49e5f0`, Join provider `49e9d0`, address
  parsing `49ea70`, Join `49e800`, session poll `49eae0`, full leave `4a65e0`,
  Start preflight `49abd0`, and safe car metadata lookup `439a50`.
  A 10 ms controller poll services the native lobby, as in NET-4B; this is test
  orchestration, not a modification of guest time or production scheduling.
* `experiments/net4d1/relay.cjs` is a **test-only capacity overlay** on the
  existing byte relay. Exactly three anchored expressions change in an in-memory
  module: capacity validation, multipeer classification and neutral address pool.
  EA DATA handling, ordering, credit, stream limits and closure code are identical.
  The production factory still rejects capacities 4/8. Each run listens on a
  fresh loopback port; a child-only WebSocket URL redirect avoids the live 8004
  relay. No EA payload or transport response is fabricated.

VM identity is `(process/name, native localMachine)`, not a thread ID alone:
different independent WASM processes can allocate identical numeric thread IDs.
Native machine placeholder names `P 1`, etc. are not validated frontend player
names. Transport capacities above three are test-only, not enabled in Safari.

## Reproduction

Use the existing SDK and cache, without installing tools:

```sh
source ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
export PYTHONDONTWRITEBYTECODE=1

local/modern-tools-py313/bin/python scripts/prepare-net4d1-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net4d1-start-fixture-NEW

emcmake cmake -S experiments/net4d1 -B build/net4d1-harness-NEW -G Ninja \
  -DNET4D1_CORE="$PWD/build/web-net4b-fix-v1/libnfs_core.a" \
  -DNET4D1_FIXTURE="$PWD/build/net4d1-start-fixture-NEW"
cmake --build build/net4d1-harness-NEW -j 2

for n in 2 3 4 8; do
  node scripts/run-net4d1-start.cjs \
    build/net4d1-harness-NEW/net4d1_start.js \
    build/net4d1-start-fixture-NEW local/net4d1-N$n-NEW "$n"
done
```

Destinations must be new ignored directories; existing evidence is not overwritten.
Outputs are `result.json`, `timeline.json` and bounded per-VM logs. The result
explicitly records `raceBarriersReached=false`, `net4cStallReproduced=false`.
`pass=true` means the asserted **preflight rejection** was reproduced, not that
race synchronization passed.

## Real matrix

Five runs per size passed the native lobby/preflight assertions; the fourth run
adds VM ownership snapshots and the fifth asserts payload delivery per connection.
The chronology/ownership evidence is under
`local/net4d1-review-v1/n{2,3,4,8}-final/`.

| N | Native IDs after rejoin | Real TCP establishments including rejoin | Native dispatcher events / session applications, final run | Whole Start result | First wait/barrier |
| --- | --- | ---: | ---: | --- | --- |
| 2 | 0–1 | 2 | 6 / 2 | HOST 0, CLIENT 0 | Not reached |
| 3 | 0–2 | 3 | 15 / 6 | HOST 0, both CLIENTS 0 | Not reached |
| 4 | 0–3 | 4 | 26 / 11 | HOST 0, all CLIENTS 0 | Not reached |
| 8 | 0–7 | 8 | 90 / 41 | HOST 0, all CLIENTS 0 | Not reached |

Session bytes agree excluding the original recipient-local index word; all 40
option bytes agree. Slot mappings contain exactly the active native machine IDs.
One CLIENT leaves, the others retain their native session, and that CLIENT rejoins.
Seven simultaneous HOST streams are exercised at N=8 without increasing the
existing seven-stream limit. These are **machine session tests**, not full UI
player-readiness, race, rendering or resource-distribution tests.

The final runs capture 68/119/178/494 transport metadata events respectively.
The per-VM bound is 256; the largest observed count is 202, so none of these
runs exhausts it. Each event records VM, direction, local stream, envelope fields,
payload length, SHA-256 and a 16-byte prefix, without modifying bytes. Connect
and Accepted envelopes establish peer/stream correspondence; stream IDs alone
are not globally unique. Native callback counters distinguish dispatch types.
No type4 readiness callbacks, readiness requests or ACKs occur in these runs.
The fifth runs (`n{2,3,4,8}-delivery/`) correlate Accepted source address/port with
the correct CLIENT's Connected stream, then compare the ordered payload lengths
and SHA-256 values independently on every stream in both directions. All
2/3/4/8 establishments match, with 422/1137/2020/7232 HOST payload bytes across
their respective runs. CLIENT DATA lists are empty in this preflight workload;
their equality is **not** evidence of EA ACK generation or new bidirectional
EA negotiation. NET-4A separately exercises bidirectional transport bytes.

## Correlated N=3 chronology and exact native guard

Example: `n3-final/timeline.json`, milliseconds since controller start:

| Controller receipt/completion ms | Participant | Observed original action |
| ---: | --- | --- |
| 506.782 | HOST | Create returns 1, machine0 |
| 516.165 | HOST | Accepted CLIENT1 on stream65536, source10.0.0.4:49152 |
| 567.264 | CLIENT1 | Join returns 1, local machine1 |
| 576.420 | HOST | Accepted CLIENT2 on stream65537, source10.0.0.5:49152 |
| 632.158 | CLIENT2 | Join returns 1, local machine2 |
| 636.657 | CLIENT1 | Original full leave returns; remaining session converges to 2 |
| 692.318 | HOST | Reaccepts CLIENT1 on stream65538, source10.0.0.4:49153 |
| 745.943 | CLIENT1 | Original Join returns; shared three-machine session restored |
| 747.824–752.822 | All | Native metadata lookup returns NULL; native Start rejects before barriers |

CLIENT1 initially consumes original framed 43/126/42-byte records on socket4;
after rejoin it consumes them on socket7. CLIENT2 independently receives the
43/126/42-byte initialization plus subsequent native session/options refreshes
on its own socket4. Dispatcher counters observe original types0/1/2. These are
not the Safari Start-time 98+6 bytes, and are not relabeled as readiness ACKs.
The controller clock orders receipt/completion events; it is **not** a calibrated
guest instruction timestamp or a cross-thread latency measurement.

The complete `sub_49abd0` is included from the verified generation
`nfs3hp.25.cpp:6129`:

| Original PC | Meaning | New harness observation |
| --- | --- | --- |
| `49ac13` → `4a6690` | Find player slot for native machine | HOST finds slot0 |
| `49ac2f` | Test player record `79f5f0 + slot*96 + 8` | Byte is 0; player records uninitialized |
| `49ac38` | Return 0 for a player not ready | Exact HOST rejection in every run |
| `49ac6e` | CLIENT requires native request word `7a229c == 1` | Request not published |
| `49ac78` | Return 0 while request1 absent | Exact CLIENT rejection in every run |
| `49acb1 (60,1)` | First original readiness barrier | Not reached |
| `49acc0 (30,1)` | Second original readiness barrier | Not reached |

Start leaves session and player bytes unchanged; all ready bytes remain zero.
At the final command snapshots, the command thread owns its VM at depth1;
waiting counts can vary as the receiver polls. There is no long-running native
barrier wait in this result. Only the FIFO waiting **count**, not a reconstructed
ticket queue, is exposed by the passive mutex snapshot.

## Why no player records were fabricated

Original player builder `49a8e0` (`nfs3hp.25.cpp:5361`) reads the frontend ready
input at `49a915` and car ordinal at `49a93e`, then calls `439520` at `49a948`.
`439520` (`nfs3hp.9.cpp:14539`) obtains native metadata through `439a50` and adds
`0x31c` for its 16-byte car identifier. It has no null guard.

In every VM, the real `439a50` (`nfs3hp.10.cpp:1474`) returns NULL for the current
ordinal0. The native catalog list head at `554f70` is zero; `438a80` reads that
list. Invoking the player builder with that missing prerequisite would dereference
low/unmapped metadata, not construct a legitimate player. We do not do so.

Static original startup order at `4b5cf1..4b5cfb` is `434f20 → 43bcf0 → 439d90`.
The last routine reads real car resources and inserts catalog records through
`438b90` at `43a31f`. Original frontend callback `461270` sets/toggles `6fd508`
at `4612db/4612fc`. The current network-only fixture runs neither the complete
asset bootstrap nor that real menu callback with an original menu object.
This identifies the missing infrastructure; it does not demonstrate that those
routines themselves are broken or that file resources are unavailable.

The next harness-only increment must execute this original asset/frontend
initialization using read-only real resources and original Ready/Start inputs.
It must not substitute a metadata blob, write ready bytes, reuse a captured
Safari roster or label a barrier caller fragment as a full native Start.

## Relation to NET-4C and proposed NET-4D2 design

The Safari evidence and complete synchronization map remain in
[NET-4C](net4c-n-player-race-sync-audit.md). There, real ready player records exist:
HOST reaches `49acb1`, both CLIENTS answer request1 and wait in `49acc0`, and
HOST retains VM with the native responses queued. This new harness stops
**earlier**. It therefore does not add N-peer causal release/ACK/return evidence
or demonstrate new race-resource branches.

Static differences in unchanged `experiments/net1/barrier_admission.h`:

* `CallScope` permits indexed resource calls only for saved index<2.
* `admit` requires native machineCount exactly2.
* HOST pending checks use peer index1, gate `7a22cc`, ACK `7a22bc`, connection
  pointer `7a21f4`; the native HOST loop supports further peer indices.
* Phase-specific diagnostic counters omit resource phases17–22 and25–30.

Design only, pending the missing native-Start test:

1. Keep explicit audited callsite scopes, application/CPU/FS/owner/frame checks,
   native role/provider/phase/cancellation checks and the two exact waiting PCs.
2. Validate original active membership, local machine, slot mappings and current
   native peer index. Do not authorize merely because `N >= 3`.
3. For HOST, check that exact peer's gate, ACK and live connection using the
   original indexed tables (`7a22ca+2*i`, `7a22ba+2*i`, `7a21f0+4*i`). For
   CLIENT, verify the original HOST connection/request and local membership.
4. At already audited indexed resource callsites, require saved loop index to
   belong to the original iteration and active machine range; phase must equal
   its audited base+index. Do not admit another callsite sharing a phase number.
5. Preserve depth exactly1, actual contenders, graphic retirement before
   release, FIFO readmission, cancellation, registers and stack. Validate actual
   receiver/progress dependencies with native callbacks; queued bytes alone do
   not identify an EA message or justify a handoff.
6. Cover normal startup first: `1 → 1 → 15+i → 23+i → 31` and the audited
   conditional scene/input branches. Keep runtime Esc/Continue/finish/summary/
   early-Quit contexts separately bounded; do not grant the six unaudited
   lifecycle callsites from NET-4C or enable all N-machine runtime paths.

NET-4C's conditional complete path has `2*N+8` barrier calls per endpoint
(12/14/16/24). These remain **expected static coverage**, not NET-4D1 results.
Before production authorization, reproduce the actual N3 request/reply stall,
then demonstrate original per-peer callbacks, publication/consumption and returns
with test-only proposed admission for N2/3/4/8, including all negative controls.
**There is not yet sufficient new harness evidence to implement NET-4D2.**

## Verification, limits and integrity

* New Node/WASM executable compiles and links with `-Wall -Wextra -Werror`.
  Existing Emscripten pthread+memory-growth advisory remains; no limits changed.
* Five native lobby/preflight runs per N pass, including actual leave/rejoin;
  final per-VM metadata and ownership snapshots are retained in ignored local evidence.
* Test capacity guards pass; original production relay rejects 4/8 unchanged.
* 68 existing NET profile/generator tests pass. The regenerated default NET-4B
  header is byte-identical to v12 after the optional generator extension.
* NET-2H/I/J/K/L/M/R/S: 32 paired scenarios pass; NET-3A automatic-role early-Quit:
  four more pass. These existing controlled component fixtures do not provide
  the missing whole N-machine frontend/Start coverage.
* NET-1/NET-3 role/relay/query and NET-4A capacity regressions pass. NET-4A's
  six Node/WASM transport runs pass (automatic, mixed and fixed roles, twice).
* 15 standalone CPU/WASM probes pass (FIFO/VM, pause, threads/ownership, API,
  memory ranges/protection, video contracts, textures, fog, config, audio,
  network adapter/roles, lobby and transition). The storage worker initially
  fails without its required MEMFS directories; rerun with isolated synthetic
  directories passes and actual output sizes/content are checked. This is a
  MEMFS File test, not new IndexedDB validation.
* The real browser geometry/GPU probe cannot run with the Node-only runner
  (`window` absent); this attempted run is **not a passing GPU test**. No graphics
  source changes are made, and no new browser/GPU acceptance is claimed.
* Hash verification: **114/114 artifacts** unchanged (104 protected plus both
  five-artifact NET-4B previews); **8/8 unrelated untracked files** unchanged.
  All 841 pre-existing source/document fingerprints match except the intended
  optional-argument extension to the untracked NET-4B test generator.
* No game runs, Safari sessions, real persistent databases or saves are accessed.
  No production source, stable build, live relay, preview, commit or push changes.

Changed files are the optional extension to
`scripts/prepare-net4b-lobby-fixture.py`, the new NET-4D1 generator, runner,
test-only CMake/relay, C++/relay-profile tests and this report. Existing pending
NET-4A/B/FIX and unrelated files are retained.
