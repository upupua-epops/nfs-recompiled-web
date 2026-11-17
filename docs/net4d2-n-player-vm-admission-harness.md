# NET-4D2 — HOST admission for N-machine readiness barriers

## Result and stopping boundary

The isolated HOST-only candidate lets the original HOST consume every peer's
first readiness ACK exactly once for N=3,4,8. The first native barrier returns;
the second does not. CLIENTS retain their own VMs at `4a6b87` in the second
`49acc0 (30,1)` call, preventing further native receive processing. The HOST
cannot manufacture their second responses by yielding its own VM.

**The full NET-4D2 acceptance target is therefore not met for N>2.** No CLIENT
admission was added: the authorization explicitly restricts this candidate to
HOST and requires stopping at the next admission boundary. No production
integration or Safari preview was generated. N=2 still returns 1 from the whole
native Start function on both endpoints, with the unchanged existing policy.

Base remains `port-web`, `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`.
This is a correctness A/B, not a performance benchmark or a race simulation.

## Native audit and corrected cause

The executable is the existing local Modern PE, SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The reused NET-4D1B fixture generator checks 39,776 instruction encodings against
that PE. The new overlay changes only test instrumentation/admission hooks in
the separately generated fixture, never manually edited production C++.

| Native anchor | Evidence and contract |
| --- | --- |
| `sub_49abd0`, generated `nfs3hp.25.cpp:6129` | Whole original Ready/Start gate, after authentic frontend/car-catalog preparation. Calls `49acb1 (60,1)`, then `49acc0 (30,1)`, then sets EAX=1. Both calls use barrier ID 1; they must be distinguished by explicit caller context, not the ID alone. |
| `sub_4a6a10`, `.27.cpp:12980`, `4a6a79..4a6a89` | HOST loops ESI1 through native machineCount−1. The machine count is the high word of the original dword at `7a2274`, equivalently word `7a2276`. |
| `4a6ab0`, `4a6b60/67` | HOST waits for that peer's matching ACK at `7a22ba+2*ESI`, then clears it through the original synchronized instruction. Gate at `7a22ca+2*ESI` and connection live field+36 control the original wait. |
| `sub_4a66c0`, `.27.cpp:12052` | Native connection enumeration builds `7a21f0+4*machine` from seven 108-byte records starting at `7a22e8`. These are existing capacities, not newly enlarged buffers. |
| `sub_4a6c40`, `.27.cpp:13560`, `4a6c61..84` | Original callback resolves the actual source connection through `4a6650`, then stores the received phase in that machine's ACK slot. No test code writes that slot. |
| `experiments/net1/barrier_admission.h`, `admit` | Current production guard requires machineCount exactly 2 and HOST ESI exactly 1. Consequently N>2 receives no handoff, regardless of whether its real receivers are waiting. This is not a FIFO defect or a relay byte-loss diagnosis. |

Mode A reproduces the known causal chain: HOST owns VM at depth 1, contenders
exist, the per-peer original player refresh of 98 bytes plus response of 6 bytes are
queued, the native receiver cannot process them, and HOST remains in its first
wait. CLIENTS have answered once and already entered the second wait. Mode B
changes only HOST admission: the pending native callbacks publish ACKs, the
HOST consumes them and exits its first barrier. No ACK/message/state is supplied
by the harness in place of the original functions.

## Experimental policy and isolation

New files only:

* `experiments/net4d2/admission.h`: default-disabled, test-only candidate,
  explicit RAII caller scopes, bounded atomic counters/history and guards.
* `experiments/net4d2/CMakeLists.txt`: separate `net4d2_race` executable using
  the unchanged existing core archive.
* `tests/net4d2_race.cpp`: reuses NET-4D1B's actual native bootstrap and Start.
* `scripts/prepare-net4d2-fixture.py`: reproducible separate fixture overlay.
* `scripts/run-net4d2-race.cjs`: A/B N-VM controller, wire/ACK/ownership checks.
* This report.

No pre-existing source file changed during NET-4D2. The candidate is absent
from all production targets. Its enable export can be used only before the
first scope; A never enables it. A, and all N=2 sessions in either mode,
delegate to the exact existing `net1::barrierAdmission` decision and helper.

The N-machine branch accepts only:

* HOST at `4a6ab0`, with explicit `49acb1 (60,1)` or `49acc0 (30,1)` scope.
  It never reads or fabricates an x86 return address.
* Same application, CPU object, TLS, frame and host thread; no nested scope,
  handoff reentry or terminated CPU.
* Original TCP provider 2, session phase 3, Client-Server topology 1, no native
  cancellation; local machine 0 and an unchanged native membership snapshot.
* Exactly one mapped player slot per active native machine, valid bounded
  machine count 2..8, distinct aligned live connection records corresponding
  to every remote peer, and the actual ESI peer in the native iteration.
* Native saved phase 1, gate clear and that peer's ACK genuinely pending.
* Actual VM ownership by the harness main guest entry `600000`, depth exactly 1
  and real queued contenders. Receiver/callback entry `4df730` is not admitted.

This is a membership-based rule, not special cases for N=3,4,8 or a permission
based on queued bytes. It calls the unchanged shared
`net1::barriers::detail::handoff`: existing graphics retirement, controlled VM
release and FIFO readmission. The CPU object is byte-compared across each
successful handoff. It does not write stack, EA buffers, ACKs, cancellation,
deadlines or clocks. There is no new sleep, pacing or timeout intervention.

Each process has independent guest memory, VM and native receiver threads.
Authentic resources are copied read-only into isolated MEMFS using NET-4D1B's
existing resource contract. No IndexedDB or host save/configuration is mounted.
The existing test relay overlay uses an ephemeral loopback port; neither the
production relay nor live8004 changes. The inherited controlled native
configuration/bootstrap limits in NET-4D1B still apply.

## Final A/B matrix

Results under `local/net4d2-review-v1/`: N=2 uses `n2-{A,B}-acceptance`;
N=3/4/8 use `n{N}-{A,B}-matrix`. `matrix.json` records the combined results.
`pass` means the asserted outcome below was reproduced; `fullStartComplete`
is separately false for every N>2 run.

| N | A: HOST calls/exits | B: HOST calls/exits | CLIENT calls/exits, A and B | B first-leg HOST ACKs published/consumed | Whole Start |
| --- | --- | --- | --- | --- | --- |
| 2 | 2/2 | 2/2 | 2/2 | Original two-leg handling; candidate grants 0 | Returns1 on both, A and B |
| 3 | 1/0 | 2/1 | 2/1 on each | 1/1 for peers1,2 | Pending, A and B |
| 4 | 1/0 | 2/1 | 2/1 on each | 1/1 for peers1,2,3 | Pending, A and B |
| 8 | 1/0 | 2/1 | 2/1 on each | 1/1 for peers1..7 | Pending, A and B |

Final B HOST handoffs were 1514,1487,1610 for N=3,4,8. These include continued
opportunities for real contenders during the still-pending second wait; they
are scheduling-dependent counts, not one handoff per ACK or timing guarantees.
CLIENT candidate grants are 0. A candidate grants are 0 at every N. N=2 uses only
existing admission, with two native callbacks on each endpoint and two native
scope exits. No original timeout/cancellation is used to claim completion.

### Per-peer message and ACK evidence

For each N>2 B peer, the controller verifies:

1. Two actual six-byte HOST requests arrive at that CLIENT; one original
   six-byte response leaves the CLIENT. The complete framed bytes are
   `000404f90100` in this phase 1 path (SHA-256
   `3ec309f1411db71994ea600296e69223caf1b76ca5fef4aaa5b374696790c45f`).
   Requests and responses share this payload; direction and caller scope,
   rather than byte content alone, distinguish their meaning.
2. Original HOST callback source resolves to the matching native peer pointer.
   Publication checkpoint is after `4a6c84`; consumption is observed around
   `4a6b60/67`, with the native slot confirmed cleared. First leg: exactly one
   publication and one consumption per remote peer. Second leg: zero each.
3. Current automatic-role address assignment, accepted source address/port,
   HOST stream and CLIENT stream identify the same endpoint. Total byte counts
   and rolling hashes match in both directions, and HOST receive queues drain.
   The controller uses the final role assignment, not the initial neutral
   registration address.

Final B pending CLIENT bytes: N=3 `[104,202]`; N=4 `[300,300,300]`;
N=8 `[692,692,594,692,594,692,692]`. These include native player-refresh
messages preceding the second six-byte request; they are **not** all ACK bytes.
Wire and native callback counters, not three/few arbitrary memory samples,
establish that the second request arrived but no second response was emitted.

## Next blocking point and diagnostic limits

All N>2 CLIENTS remain at `4a6b87`, expected1, second site `49acc0`, depth 1,
with actual VM contenders. HOST has exited the first scope and is waiting at
`4a6ab0` in the second. CLIENT native clocks remain unchanged across the two
observation snapshots. Their second receive callbacks do not execute.

Some receiver snapshots show stage 3 (transport woke, VM not reacquired), with
transportWake=vmReacquired+1. Others show stage 4: that marker describes the
last completed transport wait and does **not** locate the receiver's current
later lock acquisition. The test does not demand a particular historical
marker to prove the current stall. It checks current main-thread VM ownership,
contenders, arrived bytes, unchanged callback/response counts and native wait
PC together. Exact current acquisition site in those stage 4 cases remains
unobserved; no claim that every receiver is currently inside the same wrapper.

During test development, assertions demanding exactly 6 pending CLIENT bytes,
always-stage-3 and the initial role-registration address failed. Saved traces
showed additional original player refreshes, historical wait markers and the
normal automatic-role reassignment respectively. Only those test assumptions
were corrected; no behavior was changed to make a barrier appear complete.
Earlier failed test outputs remain available locally rather than being erased.

## Negative controls and regressions

For each N>2 B HOST: 16 rejected eligibility projections (disabled, context,
caller/arguments, role/PC, session, members/connections, pending state,
ownership/entry, depth 0/2, no contenders); five invalid membership projections
(counts 0/9, absent/duplicate/stale mapping); four real guard invocations
(different CPU object, CLIENT wait PC, nested invalid scope, actual recursive
VM acquisition). All rejected without increasing grants. Thus 21 projection
checks plus 4 real guard checks per run. Projection checks do not claim to
execute an actual corrupt session or cancel a live native barrier.

Completed:

* New fixture generation, separate WASM compilation/link with `-Werror`, and
  the eight final A/B scenarios above. N=2 preserves both original returns.
* NET-2H/I/J/K/L/M/R/S and NET-3A paired suites: 36 scenarios total, including
  retained negative cases, original barriers, pause/Continue/Quit/Finish paths.
* NET-1 relay, automatic-role relay, mixed overrides/query parsing, NET-4A
  capacity 2/3, test-only N-capacity profile, and six three-guest WASM transport
  scenarios covering flow isolation, disconnect and rejoin.
* Native NET-4D1 three-machine lobby exit/rejoin/preflight baseline.
* 68 existing Python NET profile tests.
* 15 existing CPU/WASM probes: VM admission, pause input, Glide3 threads,
  Modern API/ABI, range validation, memory protection, video, textures, fog,
  config, audio, NET1 guest, automatic roles, lobby and transition; plus the
  MEMFS storage probe with its required isolated synthetic directories.
* `git diff --check`; integrity: 114 protected artifacts, eight foreign files,
  and all 857 pre-existing source files match their recorded hashes.

Existing regression binaries/core were reused because their source is
unchanged; this is not a new production rebuild. No GPU/Safari test was run:
no graphics path or graphical dependency changed, and this component harness
does not open a context. Graphics retirement/FIFO helpers are reused unchanged;
this is not new proof of rendered pixels or a browser race.

## Reproduction and integration gate

With the existing SDK environment and local caches configured:

```sh
local/modern-tools-py313/bin/python scripts/prepare-net4d2-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net4d2-frontend-fixture-v1
emcmake cmake -S experiments/net4d2 -B build/net4d2-harness-v1 -G Ninja \
  -DNET4D2_CORE="$PWD/build/web-net4b-fix-v1/libnfs_core.a" \
  -DNET4D2_FIXTURE="$PWD/build/net4d2-frontend-fixture-v1"
cmake --build build/net4d2-harness-v1 -j 2
node scripts/run-net4d2-race.cjs \
  build/net4d2-harness-v1/net4d2_race.js \
  build/net4d2-frontend-fixture-v1 local/web-data-glide3-five-fog-v1 \
  local/net4d2-review-v1/another-n3-B 3 B
```

Use a fresh output directory, N=2,3,4,8 and A/B. The runner checks fixture and
policy hashes. Results, bounded wire histories and main-runtime snapshots are
stored only under ignored `local/`; generated fixtures/binaries stay under
ignored `build/`. Controller observation intervals do not change native timers.
Owned pending test processes are stopped at the documented boundary; their
termination is not counted as a native return.

Next minimum phase: audit and authorize a separate **harness-only CLIENT**
extension for the second readiness call `49acc0 (30,1)`, `4a6b87`, with actual
N-machine membership/connection and pending-request guards. Re-run this exact
matrix and require both scopes and whole Start to return on every endpoint.
Do not enable other resource/race barriers by matching PC or phase 1 alone.
Only after that result and independent review would production integration be
justified. No later car/track loading, full race or Safari N>2 readiness is
claimed here. No cleanup, commit or push was performed.
