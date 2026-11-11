# NET-2L — Continue coordination stops at native barriers 9 → 1

Follow-up: [NET-2M](net2m-continue-admission.md) implements the separately
authorized experimental admission. This report preserves the diagnostic stage;
its statement that production was not changed describes NET-2L, not NET-2M.

## Result and scope

The NET-2K Safari logs demonstrate that Continue input reaches native code.
The client replies to original barrier9 and advances to barrier1. The host
retains its VM waiting for ACK9, with that six-byte response already queued.
Its receiver has woken but cannot enter the VM. The host consequently cannot
send the next barrier1 request. This is a reproducible native-wait/VM dependency,
not evidence of a lost Continue key, a broken Runtime8 exchange or a graphics
presentation defect.

Only diagnostic fixtures, tests and documentation change in NET-2L. No production
admission rule, game profile, executable, relay or preview is modified. The
proposed Continue admission below is **not implemented**.

## Inputs and evidence boundaries

Both complete supplied logs are from
`nfs3-net2k-runtime8-preview-20261110T122646Z`:

| Input | Native role | Bytes / lines | SHA-256 |
| --- | --- | --- | --- |
| `browser-log.txt` | CLIENT, `hostRole=0` | 1,407,255 / 1,103 | `436d020bcb589f745769c5529c0819f9aad438a03e1f9bcdaadcf7162a873823` |
| `browser-log-2.txt` | HOST, `hostRole=1` | 2,026,191 / 1,075 | `3d80c5cd1635538f0613f60211490f4f239a879d9ef92fa46e31e6b1964ecae4` |

Logs remain external, under the supplied Downloads paths. Parsed evidence,
native disassembly and verification results are in ignored
`local/net2l-review-v1/`. Event times below use the embedded native monotonic
timestamps, rather than delayed publication/download times. UTC-looking times
are their epoch-normalized representation; each VM's hold durations are measured
within its own instance. Final records are cached coherent observations, not
measurements taken synchronously by Download log.

Both policy summaries contain13 calls and13 scope exits, including one Runtime8
call, original callback, native return and scope exit. Runtime8 yields are7 on
CLIENT and6 on HOST. Passive milestones show its coordination fields cleared
at `4c56dd` and native pause set at `4c4dc4` on both machines. The user confirms
the original pause menu is visible. Those13 counters cover **authorized policy
calls**, not every later invocation of `4a6a10`: Continue sites are excluded.

## Native Continue path, checked against the Modern PE

Pinned `nfs3.exe` SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
All739 instruction byte records in the following four translated functions were
compared with that PE, independently of the smaller test fixture:

| Function | Generated source | Relevant native instructions |
| --- | --- | --- |
| `44bac0`, original frontend selection | `build/modern-glide3-game-generation-1080-v1/nfs3hp.14.cpp:12993` | `44bd6f` compares the selected resource with `PSE_CONTINUE` at `539068`; the matching branch returns action1. The separate `PSE_RESTART` comparison returns2. |
| `4c4be0`, pause action consumer | `nfs3hp.30.cpp:26603` in the same directory | `4c4c07` calls the frontend, `4c4c0c` calls `4c5720`. Only after action1 returns does the resume path clear `560108` and `7d36a0` at `4c4c2b`/`4c4c31`. |
| `4c5720`, native network control | `nfs3hp.30.cpp:29628` | Client action1 sends the original12-byte tag8/subtype1 command at `4c5a7a`. Host action1 executes `(20,9)` at `4c588d`, then `(20,1)` at `4c58af`. Client's request9 branch uses `4c59f0` and `4c5a0c`. |
| `4c5b00`, tag8 callback | `nfs3hp.30.cpp:30781` | Subtype1 branch `4c5b7e` sets host control flag `7d36c4=1`; the client branch publishes request9. |

The original sequence is **resume/control action1 → barrier9 → queue reset →
barrier1 → action1 return → native pause clear**. These are tag4 barrier
identifiers, not new packet types9/1 and not startup admission contexts.
`42d800` between the calls invokes `436d40` and `42d940`; both preserve EDX,
so the second call really receives phase1. Both barrier timeout arguments are20.
The native deadline formula is `[79c1a4] + (20 << 7)`; this audit does not
reinterpret raw native counter units as milliseconds or change their scale.

## Observed input and protocol chronology

The endpoint chronology, using embedded sample/event time rather than the
publication timestamp, is:

| Step | CLIENT | HOST |
| --- | --- | --- |
| Active race before Escape | `12:51:25.33416`: reason0, world tick532, displayed HUD tick19. | `12:51:28.32162`: reason0, world tick723, displayed HUD tick211. |
| Physical Escape | Browser keydown at `12:51:28.838`, client log line1068. | No local Escape event is recorded; the native peer coordination path is sufficient to enter Runtime8. Do not invent a host keystroke. |
| Runtime8 | Native call `.92714`, return `.92928`; original request callback/publication/consumption recorded. | Native call `.92834`, return `.92964`; original ACK callback/publication/consumption recorded. |
| Native pause/menu entry | `12:51:28.92946`, post8 `4c4dc4`, native pause1. | `12:51:28.92986`, same native milestone and pause1. |
| Continue action | Enter-down `12:51:36.49748`, native delivery, ring consumption and original12-byte control send. | Original tag8 callback `12:51:36.51622`; enters native `(20,9)` at `.54010`. |
| Last native progress | Replies to9, returns from9 at `.57078`, enters1 at `.57080`; then repeatedly observes pending1. | Sends request9 at `.54012`; subsequently repeatedly observes pending9, without consuming the client's reply. |

CLIENT pause event history retains this complete final Enter sequence, with no
reported diagnostic drops (lines1085/1094). Older ring entries can be evicted;
this is not an exhaustive history of every key in the session.

| Native normalized time | Endpoint | Observation |
| --- | --- | --- |
| `12:51:28.92946` / `.92986` | CLIENT / HOST | NET-2K post-return milestone `4c4dc4`: native pause1 after the original Runtime8 return and coordination clear. |
| `12:51:36.49748` | CLIENT | Browser Enter-down: stage10, message256, key13. |
| `.49870 → .49890 → .49896` | CLIENT | SDL delivery11, before/after VM admission12/13, native `DispatchMessageA`/WndProc14/15. |
| `.50308 → .51304` | CLIENT | Native input ring goes read16/write17 → read17/write17, capacity32: pending input is consumed. |
| `.50972` | CLIENT | Original `4a60e0` sends12 bytes, caller frame matching the native client action1 branch. |
| `.51622` | HOST | Original EA dispatcher `4a645e` receives tag8, length12. Together with the following branch this matches the resume command; the complete12-byte body is not dumped, so its subtype is established from code/control flow, not a raw payload capture. |
| `.54010 / .54012` | HOST | Enters `4a6a10(20,9)` and sends original type4 payload `04000900`. |
| `.54502 / .54508` | CLIENT | Original `4a6c40` handles that payload and `4a6ccd` publishes request9. |
| `.57064 / .57068 / .57078` | CLIENT | Enters `(20,9)`, consumes request9, sends original reply `04000900`, reaches native return `4a6c38`. |
| `.57080` | CLIENT | Enters `(20,1)` after the native intervening reset. |

The Enter-up also passes stages10–15 at `.56960`–`.57058`. There is no basis
for replacing input handling or forcing a selected UI row. Continue's exact
resource selection is not separately snapshotted; its delivered input and
subsequent unique native control path establish that resumption has begun.
Chronology is retained in CLIENT transition snapshots1086/1095 and HOST1058/1067.

## Final live wait evidence

| Observation | HOST | CLIENT |
| --- | --- | --- |
| Last sampled pending PC | `4a6ab0`, expected9 | `4a6b87`, expected1 |
| Embedded sample time | `12:51:41.94532` | `12:51:42.17622` |
| Main VM owner / guest entry | host thread7486944 / `4f7fa0` | host thread7500616 / `4f7fa0` |
| VM depth / contenders | 1 / 2 | 1 / 2 |
| Ongoing outer hold | 5405.100ms | 5605.420ms |
| Earlier same wait | 400.800ms hold | 600.940ms hold |
| Native clock / deadline, raw | 23480 / 26040 | 23288 / 25848 |
| Native cancellation / EA session | 0 / 3 | 0 / 3 |
| TCP stream | 65546, established, error0 | 4, established, error0 |
| Received / consumed / queued bytes | 3422 / 3416 / **6** | 16401 / 16401 / 0 |
| Sent bytes | 16401 | 3422 |
| Receiver thread / guest entry | 139224984 / `4df730` | 134955928 / `4df730` |
| Receiver stage | 3: woke, waiting to acquire VM | 3: woke, waiting to acquire VM |
| Receiver wakes / VM readmissions | 6328 / 6327 | 1398 / 1397 |

Native clocks/deadlines stay fixed across the two recent samples while hold
durations grow. These are repeated pending-loop observations, not an instruction
trace claiming an exact final instruction at download time. The second contender
is not identified by a complete live waiter roster; do not label it a particular
timer/input thread. There are no transport errors or fatal WASM exceptions in
these records. Matching cross-endpoint stream hashes and byte totals support
the reply reaching HOST; HOST has no subsequent original ACK9 callback.

HOST's queued six bytes are the pending reply9, correlated with CLIENT's last
original send and HOST's expected9. CLIENT's zero-byte queue is consistent with
the host never reaching its next original request1, not evidence of a lost1.
`acks22ba` and `gates22ca` remain zero at the stop. No ACK is manufactured.

Both last `pause-admission.phase` values are3. This is the **observer's native
pause eligibility reason**, derived from `7d36a0`/`7d36a8` by
`race_clock_observer.h` and `raceClockReason`, not EA phase3 or an independent
cause. Pause remains set because the native resume action has not returned.
Both final graphics windows have zero triangles, clear, presentation and finish
requests. Earlier pause windows still present many frames. Completed `vmWait`
and `vmHold` counts also fall to zero: in-flight waits/holds have not completed,
not become free. Their overlapping totals are not summed as exclusive time.
The game is stuck before further rendering, rather than presenting a newly
drawn black frame or legitimately staying idle after a completed resume.

### Race clock versus live native wait clock

Both endpoints' last distinct race samples contain world tick761, displayed
HUD tick249,248 active world updates,249 active presentation requests and
3.875 accumulated valid simulation seconds. Units are64 ticks/second, established
by the original world increment and HUD formatter. CLIENT's last distinct race
sample is `12:51:35.34088`; HOST's is `12:51:33.32608`. Both precede Continue.
Their later JSON publications repeat those exact sample timestamps and must
**not** be treated as fresh race-clock measurements after Continue.

Pause exclusions and the frozen native control path mean this record cannot
measure post-Continue simulation speed. The independent pending-loop snapshots
do establish that the separate native wait counter `79c1a4` remains23480 on
HOST and23288 on CLIENT while their VM holds grow. It is not the64-Hz world
counter `7d3684`. No conversion between the two clocks is assumed.

The final independent graphics windows are fresh aggregates: HOST ends at
`12:51:41.97796`, CLIENT at `12:51:42.24730`; each covers about5.001 seconds
with zero presentations. The preceding windows contain1184 and1086 presentation
requests respectively, partly covering pause before Continue. These requests
are not claimed to be unique visible frames or evidence that simulation ran
during pause.

## Required differential diagnosis

| Candidate | Conclusion for this session | Discriminating evidence |
| --- | --- | --- |
| A — Continue does not reach native code | Excluded as the cause of this freeze. | CLIENT Enter reaches native WndProc, the input ring consumes it and the unique resume/control path reaches barriers9 then1. The selected resource string itself is established statically, not captured as a runtime UI label. |
| B — Continue reaches a native wait | **Demonstrated.** | HOST holds `4a6ab0` pending9 while its real reply is queued; its receiver cannot acquire VM. CLIENT has completed9 and holds `4a6b87` pending1. The paired reproduction independently recreates both dependencies and resolves them only through original callbacks after test-only release. |
| C — Continue returns but pause stays set | Not the first failure here. | The barrier chain has not returned to the caller's action1 result or its pause-clear instructions. Whether another defect exists after that return remains untested. |
| D — Race resumes but WebGL stops presenting | Not the first failure here. | The original control path is blocked before native resumption. Zero fresh presentations are consistent with that blockage; no fresh post-Continue world sample proves race reactivation. Later rendering after a future fix is not validated by this diagnosis. |

This demonstrates **VM retention preventing admission**, not a defect in FIFO
queue ordering. FIFO cannot serve a queued receiver until the current outer
owner releases. The snapshots do not record an unlock/relock cycle in which
that owner overtakes a receiver: depth stays1 and its uninterrupted hold grows.
The harness witnesses the same queued-byte/no-callback condition for at least512
native polls, then verifies receiver progress through the existing FIFO path
after a test-only release. No change to the mutex's FIFO algorithm is justified.

## Controlled paired Node/WASM reproduction

`scripts/prepare-net2l-continue-fixture.py` reuses NET-2H's pinned generator:
31 whole native functions,1587 instruction-byte comparisons, four exact caller
fragments. It adds whole `42d800`, `436d40`, `42d940`, preserving the code between
9 and1. The declared test context supplies valid **empty** object/event lists
and real critical sections. Nonempty cleanup callbacks remain fatal boundaries.
The functioning test allocator is explicitly a MemMap boundary, not the native
game heap. No production code or original generated C++ is hand-edited.

Two isolated Node/WASM VMs and real guest receiver threads use the existing
NET-1 WebSocket relay, native framing, `4a6440` dispatcher and `4a6c40` callback.
Test-only admission has an explicit invocation token and the existing release/
retirement/FIFO path. It is not a new production rule.

* **20/20 retained-wait cases:** CLIENT's request9 callback/reply runs, then it
  enters1. HOST holds9 until its actual reply is queued and a receiver contends
  for at least512 further native polls. Only a test control then permits its
  release. The real callback publishes/consumes ACK9 and HOST sends request1.
  CLIENT then demonstrates its own queued-six-byte/VM-blocked wait1 before a
  second test control permits its original callback/reply. HOST consumes ACK1.
* **20/20 admitted sequence cases:** both original9→1 sequences complete without
  the forced diagnostic stops. Across40 pairs: **160 native barrier completions
  and160 original callbacks**. Each VM sends/receives/consumes12 bytes, leaving0.
  Actual framed data are `000404000900`, then `000404000100` in both directions;
  padding is not normalized or synthesized by the relay.
* Negative controls cover wrong caller/PC/role/phase, cancellation, termination,
  wrong session/machine count, ACK already satisfied, depth2, foreign owner and
  no contenders. Both Startup and Runtime8 production scopes reject these
  Continue callsites, including phase1: no authorization leaks from NET-2I/K.
* Each admitted release checks the entire CPU object and280 caller-frame bytes
  unchanged, ownership returned, and retirement before release. Callee-saved ABI
  is checked around the caller fragments. EDX is volatile after the native
  barrier; the second call's EDX=1 is verified by its original pre-call code and
  original phase1 messages, not by an invalid post-return EDX assertion.
* The native clock remains0 throughout the component test; no clock writes,
  synthetic ACKs, sleeps or artificial game deadlines produce completion.

Final evidence: `local/net2l-paired-final-v2/results.json`;
four CPU fixture tests in `tests/test_net2l_fixture.py` pass. An initial test
assertion incorrectly required EDX=1 after a volatile native return; it was
corrected in the test only before the final20-repetition run.

Historical variants were rebuilt into **new test directories**, not over old
artifacts, and each passed20 retained cases plus20 admitted sequences:
NET-2H520 barriers/callbacks, actual NET-2I520, actual NET-2K80. Results are in
`local/net2l-net2{h,i,k}-regression-v1/`. All23 Python fixture/profile checks
pass when invoked through their supported individual CLIs. `unittest discover`
is incompatible with the existing NET-2H test's positional fixture argument;
that invocation failed before its tests ran and was replaced by the supported
direct invocations, without modifying the legacy test.

The preserved NET-2J test-only Runtime8 results in
`local/net2k-net2j-final-v3/results.json` were also rechecked:20 retention8 cases
and20 admitted cases,80 original barrier completions and80 callbacks. They are
existing component evidence, not a newly rerun Safari test or a new build.

The eight existing CPU/WASM diagnostic executables for NET-1 guest/address/
connect, lobby observer, transition observer, VM admission, pause input and
Glide3 thread ownership were rerun unchanged and exited0. The temporary launcher
and log-download Node regressions also pass. Logs are under
`local/net2l-review-v1/`. These existing executables were not rebuilt; the paired
H/I/K/L harnesses above were rebuilt from current test sources.

GPU, UI selection, nonempty queue reset,
actual timer dispatch, world resumption and the complete two-Safari Continue
cycle are outside this Node component. No GPU equivalence claim is added.

To repeat the reviewed paired component, use the existing isolated binary and
fixture with a **new** ignored results directory (the runner refuses overwrite):

```sh
"../emsdk/node/24.19.0_64bit/bin/node" scripts/run-net2h-paired.cjs \
  build/net2l-paired-wasm-v1/net2h_paired.js \
  build/net2l-continue-fixture-v1 local/net2l-paired-repeat-v1 20
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_net2l_fixture.py -v
```

The Python acceptance check deliberately reads the reviewed final-v2 evidence.
For a fresh build, generate an unused fixture destination with
`prepare-net2l-continue-fixture.py`, configure `experiments/net2h` with the existing
Emscripten toolchain/core archive, `NET2L_CONTINUE=ON`, `NET2H_BLOCKED_PHASE=9`,
`NET2I_PRODUCTION_ADMISSION=OFF`, and use the resulting fixture in the runner.

## Minimum proposed correction — requires separate implementation

Use a distinct experimental Continue context for these **four** audited calls:

| Native role | Exact callsite | Arguments |
| --- | --- | --- |
| HOST | `4c588d` | `(20,9)` |
| CLIENT | `4c59f0` | `(20,9)` |
| HOST | `4c58af` | `(20,1)` |
| CLIENT | `4c5a0c` | `(20,1)` |

Admission must require the explicit original-call context, correct role/arguments,
native pending state at the respective `4a6ab0`/`4a6b87` PC, noncancelled session,
VM ownership/depth1 and actual contenders. Reuse existing safe graphics retirement
and FIFO readmission. Do not extend Startup authorization merely because phase1
recurs. Native resets, timeout checks, responses and pause clearing stay native.
There is no reason to admit restart/quit/other runtime actions based on this test.

After that separately reviewed change, the next acceptance is one two-Safari
Continue cycle: Runtime8 completion, original9 and1 callbacks/publications/
consumptions/returns at both ends, native pause clear, resumed world updates and
presentations. No additional generic reproduction or new preview is needed to
establish the present diagnosis. Safari resumption remains **unfixed/unvalidated**.

Future implementation/acceptance risks are explicit:

* The two resume phase1 sites must not inherit startup admission merely by
  sharing a phase number or wait PC. Wrong role, timeout, identifier, caller,
  frame, recursive owner, cancellation and already-satisfied state must refuse.
* Keep graphics retirement before the outer VM release and preserve native
  state changes made by callbacks, while preserving the caller's CPU and stack.
  The Node test does not create a real GPU lease.
* The real pause menu and nonempty object/event queues are outside the component
  fixture. A successful9→1 exchange does not prove their cleanup or world reentry.
* A separately authorized preview must retain temporary MEMFS and stable assets.
  The two-Safari acceptance must observe the native pause clear and actual world/
  presentation progress on both sides, rather than only callback counters. Stop
  at any different wait; do not admit restart/exit or unrelated barriers implicitly.

## Preservation

Production sources, NET-2I/NET-2K admission, FIFO, clocks, physics, renderer and
saves are untouched. No browser or race was run by the agent. No executable
preview was generated; new WASM outputs are isolated test harnesses only.
Final preservation checks cover69 protected artifacts (the previous64 plus the
five NET-2K artifacts),318 NET-2K production-source fingerprints and the eight
unrelated files. Checkpoint remains `bc0ec6e` on `port-web`, index empty.
All pending prior work is retained; no cleanup, commit or push.

Files changed for this diagnosis only:

* New `scripts/prepare-net2l-continue-fixture.py` and
  `tests/test_net2l_fixture.py`: PE-pinned component and acceptance checks.
* `experiments/net2h/CMakeLists.txt`, `tests/net2h_paired.cpp`,
  `scripts/run-net2h-paired.cjs`: opt-in test-only9→1 scenario, empty queue
  fixtures, asymmetric retained-wait evidence and corresponding wire checks;
  default historical modes retained and rerun.
* This report and the NET-2L status entry in `docs/net1-websocket-lobby.md`.
