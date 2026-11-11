# NET-2J: Escape-associated freeze before the native pause menu

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, `port-web`.
Preview examined: `nfs3-net2i-common-barrier-preview-20261110T043042Z`.
This increment changes **tests and documentation only**. No new production
admission policy, renderer change, game build or preview is produced.

## Conclusion and evidence boundary

The captured freeze is a **bilateral VM-retention deadlock in runtime barrier8**,
at the single original CALL `0x4c56c7` in `sub_4c55a0`. It occurs before the
coordinated transition can enter the native pause/menu path. Client cannot
process the pending host request while retaining its VM; host waits for the
client's original reply while retaining its own VM. Native clocks stop too,
so the original deadline cannot expire. FIFO cannot admit contenders until
ownership is actually released.

This is not a failure of the twelve startup barriers. Both captures contain
matching original consumption and return sequences:
`1,1,15,16,23,24,31,13,3,4,5,6`, with calls=scopeExits=12 and twelve original
callbacks each. The user confirms both Safari instances entered the race.
That is not a completed multiplayer-race, determinism or all-controls claim.

**`pause-admission.phase=4` means hidden page, not native pause.** The value3
means pause; neither log records3. Both endpoints eventually stop presenting,
not only log4. A final phase0 or a repeated race-clock JSON is not evidence of
continued execution: the observer itself stops being sampled in the wait.

The physical Escape event is **not timestamped end to end** by these captures.
The user reports Escape as the trigger; the client records the matching native
control intent. The independent SDL/Win32 input contract passes, but this is
not proof of the exact physical event's delivery. The demonstrated downstream
freeze must be distinguished from that input-observation gap.

## Complete inputs and roles

The externally supplied browser logs were read in full, not only their tails.
No fatal browser/WASM exception, abort or exit is recorded. The final transport
snapshots have dead0 and stream error0.

| File suffix | Native role from `hostRole` | Size / lines | SHA-256 |
| --- | --- | --- | --- |
| `browser-log-3.txt` | CLIENT, `hostRole=0`, local machine1 | 2,196,314 bytes / 1,035 lines | `1426b10d24699378ff85a15bede63f6167913d99908913042a3c444ce857bd58` |
| `browser-log-4.txt` | HOST, `hostRole=1`, local machine0 | 2,213,037 bytes / 999 lines | `5012d38180103fd4a80b5409d17019cd8c34777cd700f21e1fc67e94043b225e` |

Main guest entry is `0x4f7fa0`, host thread7483512 **within each separate
instance**. Equal numerical host-thread IDs across separate WASM instances do
not mean a shared mutex. Network snapshots identify entry `0x4df730`; the
active stream worker has host thread134953456 on client and135568808 on host.

Ignored evidence: `local/net2j-review-v1/` contains parsed full logs, deduplicated
correlation, native byte checks and integrity results. Native milliseconds,
not the later JS log-publication timestamp, establish event order below.

## Timeline, using captured native monotonic timestamps

| UTC | Endpoint | Evidence and interpretation |
| --- | --- | --- |
| `04:43:00.15320` / `.15352` | CLIENT / HOST | Last startup scope exits (barrier6). World/countdown work and original input messages continue; the observer reports active race from about `04:43:08`. |
| `04:43:59.77998` | HOST | Observer0 ->4. The hidden exclusion lasts18.80572 seconds. During it world ticks, timer dispatches and graphics continue; it is not the freeze. |
| `04:44:18.58570` | HOST | Observer4 ->0. The hidden period ends before the runtime barrier. |
| `04:44:20.92676` | CLIENT | Original `sub_4c55a0` entered with **EAX=1**. This is the native coordination-trigger input, consistent with the user's Escape report. No observer pause3 is entered. |
| `04:44:20.92734` | HOST | Native dispatcher `0x4a645e`, **message tag8**, length12. |
| `04:44:20.93030` | CLIENT | Native dispatcher receives corresponding tag8, length12. Both dispatch-kind counters have one tag8. |
| `04:44:20.98948` | CLIENT | Original `sub_4a6a10`, EAX30 / EDX8, caller ECX2591. Then pending PC `0x4a6b87`. |
| `04:44:20.99960` | HOST | Original `sub_4a6a10`, EAX30 / EDX8, ECX2591. Original send `sub_4a60e0` records four-byte payload **`04000800`**. Then pending PC `0x4a6ab0`. |
| `04:44:23.40150` | HOST | Native clock16057, deadline19897, ACKs/gates0, cancellation0, depth1, two contenders, current hold2401.780 ms. |
| `04:44:24.59260` | CLIENT | Native clock15818, deadline19658, request0, cancellation0, depth1, three contenders, current hold3603.140 ms. |
| `04:44:28.40506` | HOST | Same PC/clock/deadline/state, three contenders, hold7405.340 ms. |
| `04:44:29.59690` | CLIENT | Same PC/clock/deadline/state, three contenders, hold8607.420 ms. |

Sources of the last two paired witnesses are log4 lines982/991 and log3
lines1017/1027. These are **current outer holds**, not completed-wait metrics.
Their continuous growth, fixed owner/frame/clock and pending peers identify
retention rather than repeated FIFO barging.

Both deadlines equal the frozen native clock plus `(30 << 7)` =3840 native
units. No assumption about wall seconds is needed to demonstrate failure to
expire when the native timer cannot run.

### Rendering, timers and transport at the stop

* Client graphics window ending `04:44:24.628`:87 presents; next five-second
  window ending `04:44:29.629`: **zero presents, draws, clears and GL requests**.
* Host window ending `04:44:23.577`:155 presents; next ending
  `04:44:28.578`: **all those counters zero**. The partial-window counts have
  different boundaries and are not directly comparable frame rates.
* Both zero-graphics windows have zero completed timer callbacks, VM holds and
  waits. This does **not** mean nobody is waiting: these metrics count only
  completed scopes. The native wait snapshots show a live, growing hold and
  queued contenders. Thread times must not be summed as exclusive time.
* Client final stream4: RX93745, consumed93739, **six queued**, state5/error0.
  Host stream65545: TX93745; RX=consumed21076, queued0, state5/error0.
* The host's last captured original barrier send is type4/identifier8; native
  framing adds a two-byte size to its four-byte payload. The queued tail is
  consistent with that six-byte request and ordered byte totals match. Its
  contents were not directly dumped at the client; the harness checks the
  actual framed request independently.
* Type4 dispatch counts remain12 on both sides: startup only. No callback for
  the new request/reply8 is observed. The client has not emitted its reply8,
  so host ACK8 remaining zero is expected.
* Host transport worker stops at stage3:6895 wakes /6894 VM readmissions.
  Client's last wait record is stage4,5153/5153; it is historical transport-wait
  state, **not** proof that the receiver currently runs. Its earlier dispatcher
  snapshot and all consumption/read-check counters stop progressing. We cannot
  name the precise instruction of every blocked receiver from this publication.

The CPU wait precedes absence of graphics work. There is no evidence of a
blocked GL finish, shader, presentation copy or failed canvas/context operation
causing this freeze. The last race-clock snapshots themselves are stale:
client sample `04:44:20.34512`, ticks5140; host sample `04:44:20.68886`, ticks5162.
Later publication of identical JSON cannot prove either car is still moving.

## Native path and state meanings

The pinned Modern executable remains SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Offline verification compares **790 unique instruction sequences in 11 reviewed
functions** with its PE bytes, with zero mismatches, and checks the tag8 jump
table and `4c56c7` CALL displacement. Addresses below refer to the unmodified
`build/modern-glide3-game-generation-1080-v1` generation.

1. SDL key translation in `src/lib/window.cpp` maps Escape to WM key27.
   `GetMessageA`/`DispatchMessageA` in `src/lib/winapi/user32.cpp` handle VM
   release/readmission and native WndProc invocation. These captures cannot
   establish that exact event's per-stage times: `pauseaudit::key` records
   only while `active()==(observer reason3)`, including browser stage10.
   DiagnosticDrops0 means no attempted record was lost; it does not mean
   an Escape trace was enabled while reason0 or4.
2. Native `sub_48f7b0` (`nfs3hp.23.cpp:21736`) reads the per-input-frame action
   ring at `79c2b8`, indexed by `7d3688`. Its arguments1/1 test the rising edge
   of action bit1. This is not a direct WM keycode or an invented pause flag.
3. Active-world `sub_4c4e40` calls `sub_4c4de0` at `4c4fb9`, or `4c52d4` on the
   other world-step branch. `sub_4c4de0` (`.30.cpp:27126`) applies native world/
   mode guards, may test that action, then calls **`sub_4c55a0`** at `4c4e20`.
4. `sub_4c55a0` (`.30.cpp:29287`) coordinates a common input cursor. A client
   trigger sends original **tag8/subtype0**, length12; host `sub_4c5b00`
   (`.30.cpp:30781`, branch `4c5b1d`) selects a cursor using `4c6970` and
   broadcasts it. Client branch `4c5b67` stores it. Both set `7d36c0` pending.
   The capture records the tag8 dispatches and target2591 at the barrier, but
   not the entire tag8 payload; subtype0 is inferred from the matching native
   path, not a separate payload dump.
5. `4c69a0` reads the actual consumed input cursor `7d5714`. Once it reaches
   `7d36c8`, the original caller stores the common target in `7d36cc`, sets
   `560108`, clears `7d36c4`, and CALLs `4a6a10(30,8)` at **`4c56c7`**.
   There is exactly one direct audited caller for this runtime barrier8.
   The captured EBP/ESP nesting also agrees with this caller's six-register
   prologue,12-byte locals and the barrier's five-register prologue.
6. Whole `sub_4a6a10` (`.27.cpp:12980`) sends original tag4/identifier8,
   waits at the captured PCs, and calls the native callback pump `4e7630(0)`.
   That pump does not release VM. Original callback `4a6c40`
   (`.27.cpp:13560`) needs a receiver admitted to VM to publish request/ACK8.
7. Only **after** matching barrier8 does `4c55a0` flush the native queue,
   clear coordination fields and run its separate `4f0100` callback wait.
   A successful result returns to `4c4de0`, then **`4c4d80`**
   (`.30.cpp:27027`) sets native `7d36a0=1` and performs pause setup.
   The snapshots stop **before** this successful continuation.
8. Later paused control/UI code `4c4be0 -> 44bac0 -> 4c5720` has other native
   control barriers, including9/1. Neither their success nor an interactive
   menu/restart/resume is established here. They must not be silently covered
   by a change justified only by this runtime8 evidence.

Do not confuse **message tag8**, **type4 barrier identifier8**, observer reason4,
or native EA session state3. They belong to separate contracts. The latter
remains3 and cancel0 on both endpoints; the traces do not show divergent
negotiated session state. In particular, 0 ->4 in the pause-admission report
is not a transition to a native pause menu or a native exit.

Both fullscreen reports remain `active=false`. The fullscreen Escape listener
observes without intercepting the key; there is no evidence of fullscreen exit
as the failure. The hidden observation changes diagnostic eligibility only,
not the game's physics or native timing.

## Controlled Node/WASM reproduction

Evidence: `local/net2j-paired-final-v1/results.json`, per-role logs and relay
captures. **20/20 retention8 pairs** and20/20 immediate-admission component
pairs pass: **80 original barrier completions and80 original callbacks** across
80 isolated endpoint processes.

The small NET-2J wrapper extracts original `4c56a9..4c56cc` argument setup/CALL
from `4c55a0` and reuses all28 whole NET-2H barrier/stream/callback functions,
real VM/FIFO/critical sections/guest receiver threads, and unchanged relay.
The two roles use the same pinned CALL. It does not manufacture a return PC,
EA message, request or ACK. Default NET-2H/NET-2I modes remain unchanged.
Negative predicate fixtures temporarily arrange and restore exclusion values,
without executing native protocol instructions in that state. Those unit
preconditions never complete a paired barrier or substitute a real callback.

In the retention case, the harness deliberately withholds its **test-only**
admission until the client has six actual request bytes queued, no recv/
consumption/callback, depth1, a real queued receiver, and at least512 native
pending iterations after that witness. NET-2I's actual helper is checked to
refuse runtime CALL `4c56c7`; its startup-only allowlist remains correct.
The test then enables client release/readmission: the original receiver
publishes8, the original barrier consumes it and sends its reply. Host is
still held until the same six-byte pending witness is demonstrated there.
Only then is host admitted, its original handler publishes ACK8, and its
original barrier consumes it and returns. Per endpoint TX=RX=consumed6,
queued0, cancel0. CPU/frame equality, caller ABI, release-hook ordering,
real FIFO ownership and cleanup checks pass.

This proves the **captured downstream blocking mechanism**, not a complete
SDL Escape -> native pause menu -> Resume test. It starts from an explicit
established-session fixture and the real runtime CALL fragment. It does not
execute the world loop, action producer, whole cursor/tag8 negotiation,
full CRT heap, actual timer thread, GPU context or UI/menu callbacks. Native
clock stays at zero, not accelerated to escape the wait. A full end-to-end
Escape/resume claim would require those components; it is deliberately not
fabricated in this test. These limitations are the same type as NET-2H's
component boundary and do not negate the actual Safari wait/ownership evidence.

Additional checks:

* NET-2I production-helper regression:20/20 retention16 and20/20 twelve-call
  sequences,520 original barriers and520 callbacks. Startup policy is unchanged.
* Four pinned NET-2J fixture/result checks and four NET-2I profile checks pass.
* Existing native-clock observer test verifies reason3 versus reason4 and
  normal/double/half, hidden, pause and stale/discontinuous eligibility cases.
* Existing Node SDL/GetMessage/Dispatch test passes ten keys including Escape,
  with a **WndProc ABI double**. It is not native menu or physical input proof.

No browser/game session or GPU run is automated in this task. No generated
production translation or previous harness executable is overwritten.

### Reproduce with existing tools

```sh
python3 -B scripts/prepare-net2j-runtime-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net2j-runtime-fixture-NEW
```

Configure `experiments/net2h` in a fresh standalone build, using the existing
Emscripten toolchain, `EM_CACHE=local/emscripten-cache`,
`EM_PORTS=local/emscripten-ports`, `NET2H_CORE` pointing at the existing unchanged
`build/web-net1-v1/libnfs_core.a`, the new `NET2H_FIXTURE`,
`NET2H_BLOCKED_PHASE=8` and `NET2I_PRODUCTION_ADMISSION=OFF`.
Build only `net2h_paired`, then run with the existing SDK Node:

```sh
node scripts/run-net2h-paired.cjs \
  build/net2j-paired-wasm-NEW/net2h_paired.js \
  build/net2j-runtime-fixture-NEW local/net2j-paired-NEW 20
python3 -B tests/test_net2j_fixture.py -v
```

The acceptance test defaults to the recorded `-v1` fixture/result paths;
adjust those test constants if deliberately using different reproduction paths.
The runner uses an ephemeral loopback relay and does not reserve roles8002 or
modify the functional server8001. Its watchdog fails a stuck test; it does not
advance a guest deadline or publish protocol state.

## Proposed minimum production increment — not implemented

Add **one explicitly authenticated runtime caller**: `4c56c7`, timeout30,
identifier8, both roles. Preserve all twelve NET-2I startup rules. Keep it an
opt-in NET experimental profile, rather than admitting all callers of the same
pending PCs or all runtime identifiers.

Use the same explicit CPU/thread/FS/frame scope and retirement/unlock/FIFO
readmission. In addition to the existing pending/role/session/cancel/depth1/
contender/connection guards, validate the native coordination context:
`7d36c0` pending, nonzero target `7d36c8`, target copied to `7d36cc`,
consumed cursor at/after target and native `560108` set. Capture the target at
the caller, without using the guest return slot, so another same-PC call cannot
borrow authority. Test those guards before adding production behavior.

Do not require a locally pressed Escape on both sides: the host legitimately
enters from the received native coordination message with EAX0. Do not change
input credits, tag8 contents, ACKs, deadlines or the global mutex/FIFO policy.
Both pending roles need admission for the complete original request/reply.

For the later manual test, add only a bounded **NET-only** Escape stage trace
while in the world loop (not only when already paused), a one-time native
action1 observation and coordination-context snapshot at this CALL. That
would close the precise missing physical-key-to-native-intent link. No new
per-frame/draw trace, broad scheduler rule or generic multi-minute run is needed.

After approval of that change, acceptance must show both original barrier8
publications/consumptions/returns, native pause entry, actual menu navigation
and native Resume. If the next original control barrier or `4f0100` wait stops,
record its caller/state and stop; this report does not authorize extending
admission to it or declare pause fixed.

## Files, preservation and status

New files: this report, `scripts/prepare-net2j-runtime-fixture.py` and
`tests/test_net2j_fixture.py`. Test-only adaptations:
`experiments/net2h/CMakeLists.txt`, `tests/net2h_paired.cpp`,
`scripts/run-net2h-paired.cjs` parameterize the controlled phase/fixture length,
retaining default16 and the real original callbacks. A short status link is
added to `docs/net1-websocket-lobby.md`.

Integrity checks match all **318 production-source fingerprints** in NET-2I,
all59 previously protected artifacts plus its five artifacts (**64 total**),
and all eight unrelated files. HEAD remains `bc0ec6e`, index empty. No stable
build, renderer, protocol, FIFO, physics, clocks, persistence or user save is
changed. No preview, cleanup, commit or push is performed.
