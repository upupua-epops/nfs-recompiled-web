# NET-4D2B — CLIENT admission for the second native readiness barrier

## Result and scope

**The combined harness candidate C completes both original readiness barriers
and whole `sub_49abd0` returns 1 on HOST and every CLIENT for N=2,3,4,8.**
Each original response is published and consumed once in the correct HOST peer
slot. Baselines A and B retain their previous outcomes. Nothing is integrated
into production or enabled in Safari.

This closes the two-call Ready/Start component test, not car/track loading,
countdown, race input, rendering, gameplay or a complete N-machine lifecycle.
The fixture's `race` target name does not imply that it simulates a race.

Published base remains `port-web`,
`2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`. The earlier NET-4A through NET-4D2
files, outputs and protected previews remain intact.

## Native audit: caller, pending condition and response

The original Modern executable remains pinned to SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Generation reuses NET-4D1B's comparison of 39,776 original instruction encodings,
802 selected native functions and 807 registered entries, then applies a separate
test overlay. No generated production C++ is manually edited.

The native anchors below refer to
`build/modern-glide3-game-generation-1080-v1/`:

| Function / source / original PC | Established meaning |
| --- | --- |
| `sub_49abd0`, `nfs3hp.25.cpp:6129`; call `49acc0`, `:6468` | Whole original frontend Ready/Start preflight. After `49acb1 (60,1)` returns, `49acb6` sets EDX1 and `49acbb` sets EAX30 before the second CALL to `4a6a10`. These are register arguments, not an invented JS barrier. |
| `sub_4a6a10`, `.27.cpp:12980` | Saves expected ID at `[EBP-4]`. EAX is the original timeout argument: deadline uses native 128 Hz clock plus `(EAX<<7)`. EDX is barrier ID1. No timeout/clock value is changed. |
| `4a6b87`, `.27.cpp:13366` | **Waiting PC, not a CALL site.** CLIENT reads the high word of `[7a229a]`, equivalently pending request word `7a229c`, and compares it with the saved ID. `4e7630(0)` pumps original callbacks but does not release VM for another guest thread. |
| `4a6b9d..4a6bb0` | Original cancellation word `7a22dc` and HOST connection live field `7a230c` control continued waiting; original deadline branches are separate from a successful response. |
| `sub_4a6c40`, `.27.cpp:13560`; publication `4a6cc7`, `:13712` | Original EA type4 callback, CLIENT branch: checks cancellation ID12, locks the original critical section and publishes HOST's request into `7a229c`. The actual source connection is `7a22e8` in the measured CLIENT path. |
| `4a6bf7..4a6c19`; clear `4a6c12`, `:13513` | Main CLIENT rechecks under the original critical section and clears its matching request. It does not wait for every other CLIENT. |
| `4a6c33`, `:13532`, then `4a6c38` | Calls original `4a60e0` with EAX=`7a22e8`, EBX4 and the native stack payload, sending its original response to HOST. The original barrier return is void; whole Start subsequently returns EAX1 at `49acc5`. |
| HOST `4a6c61..84`, `.27.cpp:13641` | Original `4a6650` maps the response's source connection to a native machine, then publishes that machine's ACK. The original HOST peer loop consumes/clears it at `4a6b60/67`. |

Both readiness invocations use ID1. Explicit CALL context and native execution
ordinal distinguish them locally; no wire epoch or new EA message is added.
Native session state 3, topology 1, barrier ID1, local machine index and the
observer's race/pause state are different namespaces. This test is before race
loading; session state 3 is not evidence of active race simulation.

## Causal comparison and callback continuation

Mode B already drains every first-leg HOST ACK but leaves CLIENTS owning their
VMs at the second wait. Second original HOST requests arrive; no corresponding
CLIENT response is emitted. Mode C releases only eligible CLIENT waits, allowing
the original receiver and callback to publish that pending request, followed by
the main thread's original consume, response and return. HOST's unchanged
candidate then consumes each actual second response and returns too.

The first development run exposed an overly strict **new harness** guard:
requiring the second callback not to have started allowed it to enter but
prevented further admission before it published. Its native critical-section
acquisition can itself release/reacquire VM. The final predicate therefore
accepts an unstarted **or one in-flight** second callback, only while publication
and consumption/response/return are still absent. Once publication completes,
the pending condition no longer permits a handoff. Dedicated order tests cover
both valid cases and reject missing/duplicate first-leg steps and out-of-order
second-leg steps. No additional native PC, caller, phase or role was admitted.
The failed initial result remains locally available; it is not counted as a pass.

## Candidate, exact guards and isolation

Only new files are introduced:

* `experiments/net4d2b/admission.h`: default-disabled CLIENT candidate and
  passive read-only witnesses; composes the unchanged NET-4D2 HOST scopes.
* `experiments/net4d2b/CMakeLists.txt`: isolated Node/WASM target, no production
  CMake integration, with fixture/core/HOST-policy/CLIENT-policy fingerprints.
* `tests/net4d2b_race.cpp`: includes the existing NET-4D1B bootstrap/Start test.
* `scripts/prepare-net4d2b-fixture.py`: reproducible overlay on the NET-4D2
  fixture, preserving its HOST checkpoints and original function bodies.
* `scripts/run-net4d2b-race.cjs`: A/B/C controller and per-connection assertions.
* This report.

No pre-existing file was changed. The HOST policy hash remains
`df7406bc96e486e11fcad053d3e9a8bfd5aab1d9e0c80769262292c7aa053f85`.
The unchanged linked core hash is
`d15cefb4ce1c5bdd5eaada760160a27b6d7d5b252856699ccd172ff6a450b127`.

Selection is explicit before the first scope: A enables neither candidate;
B enables only the original HOST candidate; C enables both. All N=2 decisions
in all three modes delegate to the accepted original admission. Every HOST
decision in C delegates to the existing NET-4D2 implementation. No role,
constant or predicate in that implementation is rewritten.

The new CLIENT branch requires all of:

1. Exact explicit `49acc0 (30,1)` scope and wait PC `4a6b87`.
2. Same application, CPU object, host thread, TLS and native frame; no nested
   scope, handoff reentry or terminated CPU. No x86 return address is read or
   fabricated to identify the caller.
3. CLIENT role, TCP provider 2, session state 3, Client-Server topology 1, no native
   cancellation. Valid native N=2..8, local machine in 1..N−1 and exactly one
   player-slot mapping for every active native machine. Identity must still
   match its original scope-entry snapshot.
4. Original mapped 108-byte HOST connection at `7a22e8`, nonzero unchanged live
   field+36. CLIENTS have one HOST connection, not synthetic links to each other.
5. Actual read-only witnesses of the complete first native request/callback,
   consumption, response call and return; only the second callback may be
   pending or in flight, with no second publication/consume/reply/return yet.
   These are harness witnesses, not guest flags or replacement protocol state.
6. Original saved phase 1 and native request word not yet equal to that phase.
7. Actual VM ownership by the test main guest entry `600000`, recursive depth
   exactly 1 and real queued contenders. Receiver/callback entry `4df730` is
   excluded. Queued TCP bytes alone never authorize a handoff.

The implementation calls the same unchanged
`net1::barriers::detail::handoff` as NET-4D2: execution-release/graphics-retirement
hook, controlled unlock and FIFO readmission. It neither retains a guest memory
reference across release nor rolls back legitimate callback effects. CPU bytes
and 28 bytes of the current native barrier stack are compared across each CLIENT
handoff. Cancellation, live connection and request state remain owned by native
code; native code decides the next branch and return after readmission.

The existing FIFO algorithm is unchanged and its dedicated CPU/WASM regression
passes. Per-run VM snapshots show ownership/depth/contender counts; they do not
provide a complete ticket-by-ticket history across the independent VMs. No
new fairness or latency bound is claimed from these observations.

## A/B/C matrix and original ACK evidence

Final evidence: `local/net4d2b-review-v1/n{2,3,4,8}-{A,B,C}-acceptance/`.
Each includes result, bounded per-VM diagnostics and controller wire chronology.
An additional C repeat for N3/4/8 uses `n{N}-C-repeat/`.
`final-matrix.json` combines the final runs and independently checks identical
prepared native bytes across A/B/C.

| N | A: whole Start / HOST scopes | B: whole Start / HOST scopes | C: whole Start / scopes on every endpoint | C HOST ACK consumption, both legs |
| --- | --- | --- | --- | --- |
| 2 | Returns1 on both;2/2 | Same;2/2 | Returns1 on both;2/2 | 2; one per leg for peer1 |
| 3 | Pending;1/0 | Pending;2/1 | Returns1 on all3;2/2 | 4; one per leg for peers1,2 |
| 4 | Pending;1/0 | Pending;2/1 | Returns1 on all4;2/2 | 6; one per leg for peers1..3 |
| 8 | Pending;1/0 | Pending;2/1 | Returns1 on all8;2/2 | 14; one per leg for peers1..7 |

For N>2, each CLIENT has2 calls/1 exit in A and B. No candidate grants occur
in A; B has no CLIENT grants. C has no CLIENT-candidate grants on HOST and no
new candidate grants at N2. Prepared native session bytes, option bytes and
complete player records are compared across A/B/C and match exactly at each N.
Timing-dependent handoff counts are not fixed protocol expectations.

| C run | HOST candidate grants | CLIENT candidate grants, native machine order |
| --- | ---: | --- |
| N=2 | 0 | [0] |
| N=3 | 62 | [29,30] |
| N=4 | 89 | [43,43,43] |
| N=8 | 209 | [93,98,96,86,89,101,103] |

Each snapshot also retains rejection totals by guard. These counts include
polling and the explicit negative checks; they are not packet counts or measured
time spent waiting. The C repetitions reproduce completion, not these totals.

For each C link and each leg, assertions establish:

* Original HOST request send → that CLIENT's receive; original callback →
  native request publication → clear → response call → original return.
* That CLIENT's response send → the matching HOST stream's receive → original
  source-pointer-to-machine lookup → native ACK publication → native clear.
* Each first- and second-leg HOST peer ACK has exactly 1 publication and 1
  consumption. Each CLIENT leg has exactly 1 callback, publication, consumption,
  response call and return. HOST callback totals are 2*(N−1), each CLIENT's 2.
* Exactly two original 6-byte requests and two responses per connection, with
  complete framed payload SHA-256 matching at both ends. In this fixture the
  bytes are `000404f90100`; direction and native caller ordinal distinguish
  request/reply. The padding byte is observed, not a new protocol requirement.
* Current automatic-role address assignment plus Accepted source address/port
  maps each CLIENT's Connected stream to the correct HOST stream. Per-stream
  total bytes and rolling hashes match in both directions. C queues drain to 0
  at both ends; no peer's ACK is counted on another connection.

ACK publication can occur out of HOST iteration order. The counters are indexed
by actual source machine and leg; the native HOST loop retains its original
sequential consumption. No packets or callbacks are reordered by the controller.
For example, final N=4 C publishes peers `[3,2,1]` in the first leg and
`[1,3,2]` in the second, while each leg still consumes each matching cell once.
No native timeout, cancellation, inactive-peer exit or diagnostic drop is used
to obtain any successful C return. A/B's expected stalls likewise have none.

As in NET-4D2, receiver wait stage4 can be historical. It is not interpreted as
a current mutex PC. B's blocked CLIENT state uses arrived requests, native wait
PC, owner/depth/contenders and absent second publication/reply together.

## Negative controls and regressions

Each N>2 C CLIENT executes:

* 22 rejected fact/membership projections: disabled policy, context, wrong
  caller/arguments/phase, HOST role/wait PC, session/cancel state, inconsistent
  membership/HOST connection, invalid order, satisfied request, owner/entry,
  depth 0/2, no contenders, local index0/out of range, missing/duplicate mapping,
  and changed connection identity.
* 17 order checks: two positive pending cases (second callback not started or
  in flight), ten missing/duplicate first-leg-step negatives, duplicate second
  callback, and four prematurely completed second-leg-step negatives.
* Five real guard invocations without guest state writes: different CPU object,
  wrong wait PC, nested unauthorized context, actual recursive VM depth2 and
  handoff reentry. None increases the grant count.

Projection tests do not claim to execute a corrupt live session or inject a
cancel/ACK. HOST's original 21 projection/four real controls remain unchanged.

Completed verification:

* Separate fixture generation and Node/WASM compilation/link with warnings as
  errors; the existing pthread/memory-growth advisory remains unchanged.
* 12 final A/B/C scenarios plus three additional final C repetitions.
* 36 existing paired NET-2H/I/J/K/L/M/R/S and NET-3A scenarios, including
  lifecycle/ABI/context controls. Existing binaries reused, sources unchanged.
* NET-1 relay, NET-3 automatic/mixed-role/query checks, NET-4A capacity guards,
  test-only N relay profile and six three-guest transport scenarios.
* Native three-machine NET-4D1 lobby leave/rejoin/preflight baseline, retaining
  NET-4B's original native session coverage without fabricated frontend records.
* 68 Python NET profile tests, 15 CPU/WASM probes (FIFO, pause, threads, ABI,
  memory, video/texture/fog/config/audio and NET guest/role/lobby/transition),
  plus the isolated MEMFS File-worker storage probe.
* Hash verification: 114 protected artifacts and eight foreign files unchanged;
  all 863 pre-existing source files unchanged. No save/database access.

No GPU or Safari execution: graphics paths/dependencies were not changed and
this harness owns no WebGL context. Reusing the retirement hook does not newly
validate its behavior with pending GPU work. No new production build, browser
preview, cleanup, commit or push was performed.

## Reproduction

```sh
source ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
export PYTHONDONTWRITEBYTECODE=1

local/modern-tools-py313/bin/python scripts/prepare-net4d2b-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net4d2b-frontend-fixture-NEW
emcmake cmake -S experiments/net4d2b -B build/net4d2b-harness-NEW -G Ninja \
  -DNET4D2B_CORE="$PWD/build/web-net4b-fix-v1/libnfs_core.a" \
  -DNET4D2B_FIXTURE="$PWD/build/net4d2b-frontend-fixture-NEW"
cmake --build build/net4d2b-harness-NEW -j 2
node scripts/run-net4d2b-race.cjs \
  build/net4d2b-harness-NEW/net4d2b_race.js \
  build/net4d2b-frontend-fixture-NEW local/web-data-glide3-five-fog-v1 \
  local/net4d2b-N3-C-NEW 3 C
```

Use fresh output paths. Repeat for N2/3/4/8 and A/B/C. Final checked artifacts
use `build/net4d2b-{frontend-fixture,harness}-v3`. No previous output is replaced.
The runner verifies image/header and both policy hashes. Native payload bytes
come from the original functions; Node only observes envelopes and invokes
the same original menu/provider/Ready/Start inputs as NET-4D1B.

Independent processes use authentic resources copied into private MEMFS, no
host filesystem or IndexedDB mount. The existing test-only relay capacity
overlay listens on an ephemeral loopback port; live8004 and the production
relay are unchanged. Controller polling/watchdogs are test orchestration,
not modifications to guest time. Stopping an expected-stall A/B process is
never counted as a native return. Full frontend/display/config restoration
limitations from NET-4D1B remain in effect.

## Integration decision and remaining limits

* **Both readiness barriers complete:** yes, with C at all four tested sizes.
* **Every original ACK consumed once:** yes, separately per native peer and leg.
* **Guards and FIFO preserved:** yes within this component scope; shared helpers
  and production policy are unchanged, with dedicated regressions passing.
* **Two-machine behavior preserved:** yes in A/B/C, through original admission.
* **Enough evidence for a separate experimental integration phase:** yes for
  these two readiness calls, with independent review and subsequent Safari
  acceptance. This is not authorization or evidence for a complete N race.

A production experiment must adapt explicit scope provenance to the actual
Safari main entry (`4f7fa0`, not test entry `600000`), define lifecycle/reset of
the read-only ordering witnesses, and validate graphics retirement with real
pending work. Do not copy harness-entry or diagnostic-lifetime assumptions
blindly. No additional CALL or role receives permission by matching phase 1.

The next native loader `49acd0 →49bab0` and indexed car barriers15+i/23+i are
**not executed here**; existing fixed-two-machine/index guards there remain.
No newly observed block exists within the tested two-call path, but this does
not prove those subsequent stages will run. Production relay capacity4/8 and
full multi-peer lifecycle coverage also remain separate gates. Keep the
first integration limited to the proven contexts and stop on new evidence.
