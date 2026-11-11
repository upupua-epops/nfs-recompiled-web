# NET-2P — HOST-only admission at the native teardown barrier7

## Result and acceptance boundary

The NET-2O mechanism is reproduced with two isolated Node/WASM instances,
the real virtual TCP adapter/relay and the original EA send/framing/dispatcher/
callback functions. **20/20 retained-HOST cases and20/20 complete sequences
pass with test-only admission.** Only after that result was the experimental
production rule added. The actual rule separately passes **20/20 retained
cases and20/20 complete sequences**, including original ACK7 consumption,
native return and the rest of the original teardown function on both machines.

At implementation time this established the component correction, while
successful race finalization and bilateral results in Safari were pending.
[NET-2Q](net2q-multiplayer-validation.md) now records the user's acceptance:
both Safari instances completed a race, displayed results with their times and
returned to the main menu without blocking. This acceptance is limited to that
tested session. Barriers34/35 remain unauthorized; no protocol, message, ACK, clock,
physics, FIFO or renderer behavior is changed to manufacture progress.

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, `port-web`.
Existing pending NET work and unrelated files are preserved.

## Native audit and lifetime

The whole [NET-2O report](net2o-race-finish-diagnosis.md) was reviewed.
The pinned Modern PE remains SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
The new component verifies1,544 distinct native instruction-byte records,
original type4 callback table entry `55eccc → 4a6c40` and TCP method table
entry `566e94 → 4f7030` against that image.

| Native location | Established contract |
| --- | --- |
| `4a383b → 4a35d0`, `4a3670 → 4c4830`, `4c4865 → 4c64e0` | World cleanup precedes the guarded results path at `4a385f → 455410`. |
| `4c64e4..4c64f4` | Original load-error/mode guards precede cleanup; `4c6507` calls `4c7bb0`, then `4c650c → 4c5560`. These parent guards are statically audited, not replayed as a full world by the component. |
| **`4c556e` in `4c5560`** | Original setup `4c5564: EDX=7`, `4c5569: EAX=120`, then CALL `4a6a10`. Shared caller executes on both roles; only HOST is admitted. |
| `4a6ab0` | HOST pending ACK for peer1 at `7a22bc`. Original deadline is native clock plus `(120 << 7)`. |
| `4a6bf7..4a6c33` | CLIENT consumes its original request and sends the original response. |
| `4a6c40 → 4a6650 → 4a6c84` | HOST original callback maps the connection to the peer and publishes ACK7. |
| `4c5573..4c5580` | Only after the barrier returns: disable native input at `560100`, then invoke `4eb360` on the native input critical object at `7d36d8`. |
| `4eb360` | Calls actual `DeleteCriticalSection`, then puts the native object on the original free list with `FREE` marker. The runtime frees its resource; it does not clear the stale guest pointer slot. |
| `4c559d..4c559f` | Original teardown epilogue restores EBP/EDX and returns. The separate replay/error branch remains native. |

The component executes **whole `4c5560` and `4eb360`**, including prologue,
post-barrier input disable, actual runtime critical-section deletion, native
free-list writes and epilogue. It supplies an explicitly initialized input
critical object and selects the ordinary no-replay branch. It checks the
resource exists before deletion and is absent from the runtime resource table
afterwards. It never dereferences the freed host object. Input remains enabled
and that resource remains alive at `4c5573`; both change only through the
original instructions after the barrier.

For precision, this native cleanup recycles its critical-section wrapper; it
does not release the VM mutex itself. Those are distinct objects and lifetimes.

No native input, socket or barrier critical section is deliberately held
across the tested pending wait. Release is permitted only at outer VM depth1.
The existing application unlock invokes graphics retirement **before** VM
release, then reacquires through FIFO. No guest reference crosses that boundary.
The production `admit` function body, `handoffQueuedVm`, `WinApplication`
release hook, mutex/FIFO implementation and renderer are unchanged.

## Reproduction before production implementation

Evidence: `local/net2p-control-pairs-v3/results.json` and per-role logs.
Each run uses two private WASM memories/VMs, real guest receiver threads,
separate TLS/FS and a fresh loopback relay on an ephemeral port. Browser
databases and the production relay on8002 are not used by these tests.

1. The native HOST teardown sends identifier7 using original `4a6a10`.
2. Explicit semaphore synchronization lets the CLIENT receiver execute the
   original request callback before CLIENT enters teardown, matching Safari.
   The controller never writes a request or ACK to complete the exchange.
3. CLIENT consumes request7, sends its native six-byte framed response,
   returns and completes original teardown without any CLIENT admission.
4. HOST is held at `4a6ab0` until its queue contains exactly six bytes,
   ACK remains0, VM depth is1 and a real receiver is queued. At least512
   further pending polls are required with those conditions still true.
5. The test controller enables only the harness handoff opportunity. Original
   HOST select/recv/dispatcher/callback then publish ACK7; native instructions
   consume it, return and finish teardown.

Both endpoints transmit/receive/consume6 bytes and finish with0 queued.
These80 native barrier completions and80 callbacks are real component
execution, not a replay of all game/race/results code. The native wait clock
remains0 in this deliberately timer-free fixture; it is neither advanced nor
replaced to expire a timeout. The unspecified native padding byte is transported
as produced, not normalized.

## Minimal experimental implementation

`experiments/net1/barrier_admission.h` adds exactly one rule:

`{0x4c556e, 120, 7, HOST, nonindexed, CallKind::Finish}`.

All existing application/CPU/thread/FS/frame, pending-PC/argument, session,
two-machine TCP, live-peer/gate, native cancellation, termination, actual VM
ownership, depth1 and real-contender checks remain in the unchanged admission
body/helper. The new scope is invalid on CLIENT and masks any outer scope.
There is no authorization for CLIENT `4a6b87`, results34/35 or another callsite.

The reproducible NET-only generator requires explicit `--finish7-admission`
alongside Continue/Runtime8/common admission. With it there are18 static scopes;
without it the existing12/13/17 scope profiles are unchanged. The exact native
CALL and all guest instructions remain present. Removing the added host scopes
and passive milestones recovers the input translation byte-for-byte. No
generated C++ is edited manually and no x86 return address is read or invented.

Diagnostics advance to schema4 / policy
`audited-startup-runtime8-continue-host-finish7-v4`. Bounded history128,
nonblocking publication and existing log-volume limits remain. Identifier7
gets an exact callback counter and `hostFinish7` exposes calls, exits, native
returns and handoffs. Passive `post-finish7` events at `4c5573`/`4c559d` record
input enable, native wait clock and cancellation at both endpoints. Existing
NET-2B snapshots identify any subsequent pending PC/expected barrier.

A return counter alone is not acceptance: require the original ACK callback,
publication/consumption, cancellation0, native continuation and results at both
ends. Test fixture scope counts include independent no-contender/cancellation
units, not just paired traffic: in a typical retained case HOST reports3 scope
calls/exits but only1 paired native return; CLIENT reports0 valid finish scopes
and1 original callback. Handoff counts depend on contention, not latency.

## Tests and limits

Evidence is under ignored `local/net2p-review-v1/` and the paired directories.

| Freshly executed check | Result |
| --- | --- |
| Test-only teardown7 | 20 retained +20 sequence pairs;80 original completions/callbacks |
| Actual production HOST-only teardown7 | 20 retained +20 sequence pairs;80 original completions/callbacks; no CLIENT handoffs |
| NET-2H / NET-2I original startup | Each20 retained +20 twelve-invocation sequences; each520 completions/callbacks |
| NET-2J / NET-2K Runtime8 | Each20 retained +20 sequences; each80 completions/callbacks |
| NET-2L / NET-2M Continue9→1 | Each20 retained +20 sequences; each160 completions/callbacks |
| NET-1, lobby, transition, ABI, TLS/threads, VM FIFO, pause input, graphics ownership, range validation, config, video, Fog | Twelve freshly compiled Node/WASM regressions pass |
| NET-1/H/I/J/K/L/M/P Python checks | Pass, including exact opt-in, native image bytes, reversible translation and original callback results |
| Relay, persistence/controller, temporary/persistent/graphics launchers and log download | Pass; isolated test state, no user database access |
| CPU draw/Fog/precision contracts | Pass |
| Full Modern game compile/link | Pass in fresh `build/web-net2p-v1`; existing SDK pthread/growing-memory and large-resource-bundle warnings only |
| Safari isolated GPU probes | Context/open/close, direct and THRASH LFB/finish, normal THRASH initialization, RGB565, ARGB1555(29), ARGB4444(42), lines(19), Fog including five levels(67), opaque sky and quad regressions pass |

Production HOST runs43 guard checks per component; they cover wrong scope
kind/site/role/timeout/ID, including34/35; satisfied ACK, peer/session/gate
invalidity, no contender, recursion2, foreign CPU/thread/FS/frame, cancellation
and termination. Positive handoffs compare the entire CPU object and280 active
frame bytes, verify graphics retirement before release and preserved ownership
after reacquisition. Full native callee-saved registers and ESP are checked.
Negative predicate fixtures temporarily vary then restore their preconditions;
they do not publish an ACK or advance the paired sequence. Early native
cancellation and cancellation during a separate real contender handoff are
tested independently of paired traffic.

Reproduce with the installed SDK and fresh ignored paths (the generator refuses
to overwrite a fixture): run `scripts/prepare-net2p-finish-fixture.py` with
`--game build/modern-glide3-game-generation-1080-v1`, the pinned `--binary`,
`--output` and optional `--production`. Configure `experiments/net2h` with
`NET2P_FINISH=ON`, `NET2H_BLOCKED_PHASE=7`, its fixture/core paths and, for the
production variant, `NET2I_PRODUCTION_ADMISSION=ON`. Build `net2h_paired`, then
run `scripts/run-net2h-paired.cjs BUILD/net2h_paired.js FIXTURE NEW_LOCAL_OUTPUT 20`
using the installed Node. Actual inputs are
`build/net2p-finish-fixture-control-v1`,
`build/net2p-finish-fixture-production-v2`,
`build/net2p-paired-control-v1` and `build/net2p-paired-production-v1`.
`python3 -B tests/test_net2p_profile.py -v` checks the recorded final pairs and
the generated profile; other NET fixture tests retain their existing explicit
fixture-argument conventions.

The existing isolated GPU probe is unchanged. Its29 historical THRASH RGBA
sample results are exactly identical to NET-2M evidence. That is sample equality,
not a claim of complete race-frame pixel identity. The paired component uses
an observable retirement callback rather than a live WebGL lease; separate
thread/ownership tests and GPU regressions cover their respective contracts.
Neither test combination validates multiplayer results in Safari or Windows
visual parity. Prior NET-2N Continue acceptance and NET-2O captured finish
evidence remain historical references, not newly repeated manual validations.

## Preview and one manual session

Build: **`nfs3-net2p-finish7-preview-20261110T231852Z`**.

HOST:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2p-finish7-preview-20261110T231852Z/nfs3hp.html?netRole=host`

CLIENT:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2p-finish7-preview-20261110T231852Z/nfs3hp.html?netRole=client`

Temporary MEMFS only: no IDBFS mount, migration or access to user saves.
The resource bundle is identical to NET-2M. HTTP HTML/JS/WASM/manifest hashes,
data content length, HOST/CLIENT links and COOP/COEP pass. The main URL retains
its original HTTP hash. The existing relay remains `ws://127.0.0.1:8002/net1`.

1. Close earlier NET sessions, open the two links in the usual two Safari
   instances and establish the original TCP/IP lobby using host `10.0.0.1`.
2. Finish the race at both endpoints. Check whether both progress to the
   original results screen and whether the times are shown; no diagnostic
   marker or console action is needed.
3. Download both logs before reloading. If either freezes, download both at
   that point and stop rather than trying other menu transitions.

Identify files as `nfs3-net2p-finish7-preview-20261110T231852Z-host-browser-log.txt`
and `...-client-browser-log.txt`. Need HOST original callback/ACK7 publication,
consumption, native return and post-teardown events, CLIENT native return,
subsequent presentation/progress and the first later wait if any. A subsequent
34/35 or other wait requires separate evidence and authorization; it is not
automatically admitted by this increment.

## Diff and preservation

Production behavior changes only in the NET-only policy header and opt-in
translation adapters (`scripts/net2i_profile.py`,
`scripts/prepare-net1-address-profile.py`). `cmake/Web.cmake` adds the separate
preview notice. The common `admit` body and release/FIFO machinery are unchanged.
Tests add `scripts/prepare-net2p-finish-fixture.py`, `tests/test_net2p_profile.py`
and bounded extensions to the existing paired C++ harness, runner and CMake.
This report is the documentation addition. Task-only diffs are saved in
`local/net2p-review-v1/net2p-only.diff`; earlier pending NET work is not
misrepresented as this increment.

All74 previously protected artifacts and all eight unrelated files retain
their hashes. Of318 NET-2M production-source fingerprints,316 are unchanged;
the only differences are the authorized policy header and preview notice.
The five new preview artifacts and318 source fingerprints match its manifest.
Glide2/3 stable builds, the principal URL, original inputs, resources, physics,
clocks, renderer, Draw/Dispatch sampling, FIFO and saved data are preserved.
HEAD remains `bc0ec6e` on `port-web`, index empty. No cleanup, commit or push.
