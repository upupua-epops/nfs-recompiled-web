# NET-2B: diagnose the original lobby-to-race transition

Historical diagnostic increment. The subsequent user capture confirms the
phase-1 retention mechanism; see [NET-2C phase-1 admission](net2c-phase1-admission.md)
for the exact host/client evidence and isolated correction. Statements below
about a conditional, unimplemented correction describe NET-2B at its creation.

Baseline: published NET-1 commit `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`,
`port-web`, with the uncommitted NET-2A passive audit preserved. No production
scheduling/protocol correction is implemented in this increment.

## Real Safari evidence, 133349Z

Inputs are the user's `nfs3-net2a-lobby-preview-20261104T133349Z-browser-log.txt`
(host) and `-browser-log-2.txt` (client), retained outside Git in Downloads.
The user confirms that the lobby displayed/updated correctly on both instances;
no screenshots were taken. Starting the race left the lobby frozen and did not
show a race. This is a **hang symptom, not a confirmed crash**.

| UTC | Correlated observation |
|---|---|
| 13:58:46.299–.764 | Host accepts the first stream; native EA join, session/options/player delivery; host UI changes from pending to CLIENT. |
| 13:58:54.796 onward | Host track changes 0→1, then back to 0 at 13:59:12.344. Native kind-2 records and client consumers propagate the changed options. Other changed raw fields remain unnamed where their UI semantics are unknown. |
| 13:59:23.674 / 13:59:31.174 | First departure/rejoin: host mapping/count becomes one machine, slot 1 is drawn empty, then a new stream is accepted and CLIENT reappears. |
| 13:59:36.252 / 13:59:57.814 | Second departure/rejoin: same native sequence. Final stream is host 65541 / client 10, source port 49154. These are transport IDs, not player-slot IDs. |
| 14:00:06.945–.948 | Client sends 16 bytes; host dispatches original EA kind 10 to `0x42d710`. Its relation to Start is not logged; this alone does not identify a start command. |
| 14:00:18.961–.966 | Client player record's byte +8 becomes 1; host receives and rebroadcasts the exact 96-byte record. Native UI callback analysis below identifies this as preparation. Host's byte remains 0. |
| 14:00:27.000–.002 | Host sends its own prepared player record (98 framed bytes); client receives/copies it. Both latest coherent states have prepared bytes `[1,1]`, two machines and matching active records/options. |
| 14:00:27.040 | Last captured client send witnesses: 98 bytes, then **6 bytes**, hash 1032427787. The limited diagnostics do not expose the latter's raw payload/type. It is consistent with the first four-byte barrier message plus native length prefix, but that interpretation still requires the new observation. |
| 14:00:28.771–.33.772 | Both documents continue exporting JavaScript diagnostics. Approximate VM owner snapshots name each document's main entry `0x4f7fa0`. Client's last full five-second window has zero swaps, GL work and completed timer callbacks. Host's final window includes only the earlier 68 swaps / 137 completed timer callbacks before its apparent stop. |

Last native state observations are host `0x49aa73` at 14:00:27.001 and client
`0x49b3de` at 14:00:27.002. These are **last observed checkpoints**, not the
current PCs of frozen threads. Host diagnostics end at 14:00:33.477; client at
14:00:36.008. No assertion, abort, fatal JS exception or WASM trap is recorded.
The absence of such a record does not guarantee no unobserved error occurred.

The two active 96-byte player records agree byte-for-byte: HOST hash 2921062981,
CLIENT hash 701410667. Both endpoints' options hash is 626175003, the full 40
bytes agree, as do the 14 captured configuration values. Normalized session
hash is 161892926, local machine indices are correctly different (0/1), and the
mapping is `[0,1,-1,-1,-1,-1,-1,-1]`. NET-2A reports zero publication drops and
invalid observations. This supports the observed lobby/configuration, not all
possible options or an independent visual comparison. The requested CLIENT2
rename is not present in these logs.

### Existing evidence stops short of the hang

Transport snapshots stop at **13:59:16**, before the later joins/start attempt.
Their empty queues cannot establish empty queues at 14:00:27. Capped send/recv
and EA-dispatch traces are not complete packet histories: missing later lines
do not prove missing sends or callbacks. No socket close/reset/error is recorded
for the final connection after the attempt, but its final queue/readiness state
is unavailable. Race observer totals remain zero/outside-race; no race simulation
or loading milestone is demonstrated.

VM wait/hold metrics record completed scopes. An acquisition or outer hold still
pending at download will not contribute a completed duration. Small reported
maximums or a zero completed-call window therefore do not disprove a hang.
Different threads' durations overlap and are not summed. Pause-audit phase 1
means outside race; it is unrelated to EA barrier ID 1. Thread identifiers are
local to each WASM document, even when their numerical values coincide.

## Original native flow and contracts

Inspected the pinned Modern executable and its verified translation, not an
Android replacement protocol. SHA-256 remains
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.

| Native code | Contract / next condition |
|---|---|
| `sub_461270`, `46128c..461301` (`nfs3hp.18.cpp`) | Existing UI activation code 13 recognizes the original `racenow` string at `0x53a9cc`. Host calls `sub_49ab60` before setting `0x6fd508=1`; client toggles that native preparation value. This is not yet track loading. |
| `sub_49a520` → `sub_49a8e0` | Existing local-change detection publishes preparation in byte +8 of the native player record, via kind 3. The logs directly observe these bytes reaching both endpoints. |
| `sub_441040`, `4415f2..441602` (`nfs3hp.12.cpp`) | Lobby loop calls its native update consumer and then `sub_49abd0`; a successful preparation result leads to `sub_49acd0` and a return of native next-screen value 6. Client separately handles request `0x21`, synchronizes it and returns 11. Those return paths are not established by the supplied logs. |
| `sub_49abd0`, `49abe3..49ac7f` | Requires at least two machines. Host resolves each machine's slot and checks byte +8. It also checks native pending callback work (`sub_49f680`, `0x7a01ec`) and player-dirty `0x7a229a`. Client waits for request `0x7a229c==1`. |
| `49ac93..49acc5` | Original player publication/gate reset, then `sub_4a6a10(0x3c,1)` followed by `(0x1e,1)`. No success is forced by the adapter. |
| `sub_4a6a10` (`nfs3hp.27.cpp`) | Native synchronization barrier. Builds kind-4 payload: type byte +0, native padding +1, phase word +2. Host broadcasts and waits for each connected machine's ack at `0x7a22ba + 2*i`, subject to `0x7a22ca + 2*i`. Client waits for `0x7a229c` to match, then clears/replies through original code. Cancellation and native deadline paths remain. |
| `sub_4a6c40`, original EA table kind 4 | On host, resolves connection→machine with `sub_4a6650` and writes that machine's phase ack. On client, writes the phase request `0x7a229c`; phase `0x0c` takes the original cancellation path. Uses the existing Enter/LeaveCriticalSection wrappers, which yield the VM through existing APIs. |
| Pending branches `4a6ab0..4a6b74` / `4a6b87..4a6bf7` | Pump native callbacks through `sub_4e7630(0)` and recheck data/flags. The pump itself does not inherently relinquish the VM. Deadline is `0x79c1a4 + (argument<<7)`; recorded here as native units, not assumed seconds. |
| `sub_49acd0` → `sub_49bab0` | Later asset/model preparation includes original phase barriers `0x0f+i`, `0x17+i`, then `0x1f`. No claim that this run reached them. `sub_4c55a0` is an additional loading/preparation boundary observed by the new profile, not a demonstrated race update. |

The TCP consumer uses original worker entry `0x4df730` / body `0x4f68c0`, native
select/peek/recv, packet callback pump and the EA dispatch table. It needs the
same VM for guest delivery/EA state publication. A FIFO mutex prevents barging
between acquisitions; it does not preempt an owner that never releases it.

## Diagnosis and controlled reproduction

**Demonstrated:** the native lobby values agree before the attempt; useful
render/timer progress stops in both captures, while browser-side export remains
alive. No crash is confirmed. A first synchronization barrier is a specific
candidate, not an assumed repetition of NET-1's join problem.

`prepare-net2b-transition-fixture.py` extracts the actual client pending branch
and original kind-4 callback from the pinned translation, checks the PE callback
table, and creates a new ignored fixture. Only fixture exit branches become
bounded Pending/Ready/Cancelled results; production instructions are unchanged.

The Node/WASM test queues six **controlled** transport bytes and a genuinely
waiting FIFO receiver using a semaphore, not arbitrary sleeps. While the main
test thread owns the VM, 500 original pending iterations remain Pending, the
receiver cannot execute and the native request word stays zero. A teardown-only
control release lets actual select/recv, original EA dispatch, original type-4
handler and real critical-section APIs publish phase 1. The next extracted poll
takes the Ready branch. It is not completion of the entire barrier or a game
race. No synthetic packet is injected into a real Safari/game session.

This proves a **conditional retention mechanism** in the client wait, not that
the actual Safari documents froze at that PC. Alternatives still include a
different barrier/phase, native callback/critical-section wait, or an unobserved
transport error. The new capture must identify the real PC, expected/received
phase, queue and owner before a production correction is justified.

Conditional minimal proposal, **not implemented**: if the actual capture shows
the owner repeatedly at the pending barrier, a queued receiver unable to acquire
the VM, and the needed phase still awaiting delivery, evaluate one safe NET-1-only
handoff boundary in that demonstrated wait. Preserve FIFO recursion/graphics
retirement and original protocol/deadline/cancellation paths. Do not copy the
join handoff blindly, alter flags, add sleeps or make timer changes. Acceptance
would require a coordinated before/after fixture and a real two-Safari capture.

## Passive capture and regressions

The new `--transition-trace` profile adds pinned PC/opcode checks for native
racenow publication, preparation decisions, barrier entry/loops/return, EA
dispatch/type-4 publication, receiver select/peek/consume and loading entry.
It alters no original instructions, CPU or EA state. Barrier visits are counted
locally; inspection is 1/16384 (network boundaries 1/128), with publication at
most 5 Hz per sampled thread. Event history is capped at 64, with at most 16
thread slots; drops/invalid observations are explicit. A thread's last sampled
PC is timestamped, not misrepresented as a complete instruction trace.
The isolated launcher also passively records the first 32 canvas Enter/primary
pointer activations, without logging typed text, consuming input or calling WASM.
These are activation candidates; the native `racenow` checkpoint identifies the
action actually processed. Absence after that bound does not prove lost input.
EA dispatch counters describe attempted dispatch; a post-handler publication PC
is needed to establish completion.

The sole shared runtime addition is `Mutex::tryAdmissionSnapshot`: try-lock
metadata once, copy owner/entry/recursive depth/queued count/current hold time,
and release metadata. Failure leaves the output untouched. Existing `lock`,
`unlock`, FIFO admission, NET-1 join handoff, blocking network waits and import
installation bodies are unchanged. No VM handoff is added by this observation.
Hold durations include wall waits and are not exclusive CPU times.

The main-runtime export reads copied host observations and current transport
state with try-locks, never acquires the guest VM or dereferences guest memory.
Its periodic JS cache is included by Download log even after guest progress
stops; the click still makes no WASM call. Queue bytes, cumulative lengths,
select/recv counters and wait stages are captured at the current time, avoiding
NET-2A's early-only transport snapshots. Browser JS remaining responsive is a
condition of export, not a promise to recover from a whole-browser hang.

Evidence is under ignored `local/net2b-review-v1/`: parsed original logs, compact
lobby evidence, fixture manifests, build/test logs and final integrity checks.
No new game/browser session or race was started automatically. The next real
lobby/start check is manual. Eleven profile checks, NET-1's three Node/WASM
probes, NET-2A observer, NET-2B conditional reproduction, native stream, real
WebSocket relay, current-core thread/FIFO/pause, launcher, download and isolated
persistence regressions pass. The real exported transition snapshot also parses
and correlates the test's six queued bytes, expected phase, pending native PC,
owner/depth/waiter, with zero observation drops/invalid reads. No equivalent real
Safari coherence/start result is inferred for the new preview. The fixture's first compile
found a test-only unused label and an incorrect namespace for a type; both were
corrected in the generator/test, with failed logs preserved. No generated C++
was patched manually and no production runtime defect was inferred from them.

Final preservation checks: 44 artifact hashes match across principal, stable
Glide2/3, NET-1 and the user-tested NET-2A preview. The final new preview's five
artifacts and 317 recorded source hashes match. HTTP200 responses match the
on-disk principal, NET-1, NET-2A, new HTML and manifest. The eight excluded files
are unchanged, HEAD remains the published NET-1 commit and the index is empty.
No existing staged preview is replaced. Compile/link pass with the already
documented preload-size and pthread memory-growth warnings. The new launcher
notice identifies the permitted single start attempt rather than retaining
NET-1's historical prohibition on any race-start attempt.

NET-2B files: `experiments/net1/transition_audit.h`, its declarations/export in
`guest.{h,cpp}`, pinned transition sites in `prepare-net1-address-profile.py`,
`prepare-net2b-transition-fixture.py`, `tests/net2b_transition.cpp`, CMake's opt-in
fixture target, the passive mutex metadata accessor, preview cache/input
observation, profile/launcher regressions and these reports. Earlier NET-2A work
is preserved. No renderer, game physics, timers, saves or relay implementation
was changed. No new tool or dependency was installed.

## One manual two-Safari reproduction

Build: **nfs3-net2b-transition-preview-20261104T143511Z**, private temporary MEMFS:

- Host: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net2b-transition-preview-20261104T143511Z/nfs3hp.html?netRole=host>
- Client: <http://127.0.0.1:8001/glide3-game-preview/nfs3-net2b-transition-preview-20261104T143511Z/nfs3hp.html?netRole=client>

Use this separate NET-2B preview. Close only older NET-1
test tabs to free its two relay roles. Use the validated original TCP host/join
flow, then the same preparation/Start procedure that froze 133349Z. Click Start
once on the host after the client is prepared. Do not reload or repeatedly
activate it if the lobby freezes.

After about ten seconds, Download log in **both** launchers without closing the
tabs. Return both logs and say whether each game view still responds. No console,
manual marker or timed drive is needed. If it progresses to a new screen/loading
or a race, report that point and stop there; race play/validation is outside this
diagnostic. Original principal, stable Glide2/3, NET-1/NET-2A previews, user saves
and the eight unrelated files must remain intact. No cleanup, commit or push.
