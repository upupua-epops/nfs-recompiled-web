# NET-4E12M — HOST Quit Race and Restart, N=3

## Conclusions and verdicts

Both supplied reproductions demonstrate **HOST VM retention during an original
menu-action barrier**, after Runtime8 completed. Their first missing progress is
the HOST receiver's processing of the original CLIENT replies, not the later
CLIENT barrier listed in the preliminary observations.

| Scenario | Demonstrated first block | Verdict for the narrow next implementation |
|---|---|---|
| A, HOST Quit Race | HOST action3 / Race Results, `4c594c -> (20,11)`; two original responses arrive but remain unread while HOST waits11 holding VM. CLIENTS have returned from11 and entered teardown7. | **SAFE TO IMPLEMENT**, harness-first, an independently authenticated HOST/N3/action3/ACK11 admission with all existing safety guards. **Not** approval or validation of complete Race Results: Finish7 N3 is a separate exposed policy gap and later results dependencies remain untested. |
| B, HOST Restart | HOST action2, `4c58cc -> (20,10)`; two original responses arrive but remain unread while HOST waits10 holding VM. CLIENTS have returned from10 and entered input initialization5. | **SAFE TO IMPLEMENT**, harness-first, an independently authenticated HOST/N3/action2/ACK10 admission with all existing safety guards. Do not expand CLIENT5 or assume restart/input6/world success. |

These verdicts authorize no code change in this audit and do not mean either
action works. The common mechanism is a missing permitted VM opportunity during
two **different** native menu-action barriers. Runtime8, HOST9/HOST1 retirement
predicates, Ready, relay or FIFO failure are not demonstrated causes here.

## Inputs, identities and limits

Preview: `nfs3-net4e12l-runtime8-retirement-preview-20261116T032558Z`.
The supplied ZIP is available locally and was used directly; no historical
capture was substituted. Its SHA256 is
`03ee1c9a67587502db2d970935bfaf066891ca31d7400e4ead04564b4a7e605c`.

Its README specifies **literal final extracts**, not six complete browser logs:
A starts at03:39:35 UTC, B at03:43:30 UTC on2026-11-16. Aggregate snapshots retain
earlier session history. In particular, startup5 in B is different from the
new pending5 after Restart, and A's larger cumulative counts include earlier
activity. The initial launch/earlier sessions cannot be reconstructed completely
from these extracts. The relevant menu transition and final pending states are
present, including original payloads and complete JSON.

| Extract name in ZIP | Original suffix | Native identity | SHA256 |
|---|---|---|---|
| `NET-4E12L-quit-host-host-log6-final.txt` | log6 | HOST0 | `e5d52d58c860d7bc852b7623be56fb8cf773c82c8bbe5dd85a85730bc1bfdac3` |
| `NET-4E12L-quit-host-client1-log5-final.txt` | log5 | CLIENT1 | `bcbad16cdd4f4a31807d9ef2ed71f07fa9e59861cf28e3396076bd35d7d7a6ba` |
| `NET-4E12L-quit-host-client2-log4-final.txt` | log4 | CLIENT2 | `8bf2e764d7e6589987e1f29f07ff616a8cb8934a00e123c9ad8ccc333a5f9b43` |
| `NET-4E12L-restart-host-log9-final.txt` | log9 | HOST0 | `45e87b033d6d93b86e43e35812d5050a95f52aed62eb12feb345df44e1a3d00a` |
| `NET-4E12L-restart-client1-log8-final.txt` | log8 | CLIENT1 | `f403405b8f84d37434190d86518dc0c29f1bd47821ecaf29db26d9abeb881019` |
| `NET-4E12L-restart-client2-log7-final.txt` | log7 | CLIENT2 | `71848ce91297d3aca99c94e02b038811c6d42ded00a64d68f2d616105541e50f` |

Identity comes from native `host/localMachine/machineCount`, slot map and
per-machine traces, corroborated by opposite TCP stream hashes. Both final
sessions are N3, original slots0/1/2. Current wait snapshots have cancel0 and
all gates0; this is not the one-retired-peer Runtime8 scenario of K/L.

Times below use embedded monotonic measurements expressed in their reported
UTC coordinate. Do not order submillisecond events across processes as if their
clocks were synchronized. Final publications can repeat earlier measurements.
Line references count the three extract header lines as supplied.

### Two incorrect preliminary callsite addresses

The actual recorded pending callsites are **`4c556e`** for CLIENT7 and
**`4c6429`** for CLIENT5. Original PE bytes establish:

- `4c54ee` lies inside the five-byte JMP at `4c54eb -> 4c4e84`.
- `4c63e9` lies inside the five-byte CALL at `4c63e8 -> 4c6a40`.

Neither proposed preliminary address is an instruction-start barrier CALL in
this executable. This audit uses the actual trace and PE callsites, without
silently treating the addresses as equivalent.

## Shared original menu/protocol contract

Pinned Modern executable SHA256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Fresh verification matched/decoded **4956 instruction encodings in22 complete
translated functions**, including menu, world, barrier, callback and framed-send
functions. Original dispatch-table bytes were also read independently.

| Native function / PC | Verified meaning |
|---|---|
| `4b6930`, bindings `4b69ba/4b69df` | Real `PSE_QUITTOPOST`/`PSE_QUITTOMAIN` widgets bind `4b6890/4b68d0`. Their confirmation helper `4b6810`, accepted callback `4b67b0`, supplies distinct UI results12/11. |
| `44bac0`, `44bd0b/44bd1b` | UI result12 becomes native action3; result11 becomes action4. UI result11 is not barrier11. Restart's native action is2; the captured coordinator branch identifies it, without claiming a separately captured physical row/click. |
| `4c4be0`, `4c4c07/4c4c0c` | Original UI handling calls `44bac0`, then network coordinator `4c5720`. Action-specific world transitions run only after that coordinator returns. |
| `4c5720`, table `4c5704` | Actions1/2/3/4/5 select `4c5883/4c58c2/4c5924/4c58e4/4c5964`. Respectively Continue9/1, Restart10, Results11, menu-return32 and separate action5/cancel11. |
| `4a6a10`, HOST `4a6a74..4a6b75` | Broadcast original type4 request, iterate original remote indices, skip natively inactive/gated peers, wait matching ACK at `4a6ab0`, clear it at `4a6b60`, then advance/return. Cancellation/liveness/deadline branches remain original. |
| `4a6c40`, `4a6c63..4a6c84` | HOST maps original connection to machine with `4a6650`, then publishes that peer's ACK. CLIENT stores original request at `4a6cc7`. |
| CLIENT `4a6c19/4a6c33/4a6c38` | Consume request, send original response, return. CLIENT need not wait for HOST consumption, so it may enter a later barrier while HOST is still in10/11. |
| `4f7030` | Original TCP framing adds a two-byte big-endian length. Bodies below are type4 plus phase word, not distinct type10/type11 messages. Stack padding is observed, not normalized. |

Generated source anchors are the verified
`build/net4e12l-runtime8-profile-v1/nfs3hp.27.cpp` (`4a6a10:13002`,
`4a6c40:13609`), `.30.cpp` (`4c4be0:26612`, `4c5720:29654`), and
`build/glide3-graphics-defaults-profile-v1/nfs3hp.14.cpp:12993` (`44bac0`),
`.28.cpp:43665` (`4b6930`). Native PCs disambiguate generated line offsets.

### A — Quit Race: action3 / Race Results

#### Chronology and original route

| Endpoint / measured time | Observed native operation |
|---|---|
| HOST 03:40:02.978420–02.998440 | Runtime8 target289; both original ACK8s publish/consume and barrier returns; native pause/menu activation. Both CLIENTS also return from this Runtime8 and activate pause. |
| HOST 09.753520 | Native barrier entry EAX20/EDX11, saved coordinator ESI3. Unique action3 CALL `4c594c`; next original continuation would be `4c5951`. |
| HOST 09.753560 | Original broadcast body `04dc0b00`. |
| CLIENT1 09.757500–09.762700 | Original type4 callback, request11 publication, `(20,11)` entry, response `04000b00`, native epilogue. |
| CLIENT2 09.757640–09.758340 | Same original11 callback/publication/response/return path. |
| CLIENT2 09.892720; CLIENT1 09.899560 | Enter `4c556e -> (120,7)` via original world teardown. Neither returns before download. |
| HOST transport sample14.657 onward | Six response bytes queued per CLIENT, no consumption; receiver waits for VM; main waits11. |

The relevant native events are retained in final `net2b-transition` JSON at
log6 line212, log5 line214, log4 line305. The scoped CLIENT7 call is also in
their `net2i-barriers.recent`. No scope-exit/native-return7 follows this call.

The actual route is **Race Results**, even though the user calls the parent
menu operation Quit Race. ESI3 and the emitted11 distinguish it from action4/32
and from action5's separate `4c5991(20,11)` branch, which sets ESI1 before calling.
No native cancellation/leave-session action is demonstrated at the block.

After a successful11, HOST should execute `4c5951 -> 42d800`, return action3
at `4c5956`, and run `4c4cee`'s results-exit branch. That branch clears original
pause/restart state and sets world-exit `7d369c=1`. The original return path
`4a35d0 -> 4c4830 -> 4c64e0 -> 4c5560` reaches **teardown7**, not an immediate
results ACK or menu-return32. CLIENTS have already followed this branch.
HOST has not: its final pending11 is before the action3 world-exit instructions.

#### Transport and VM cause

HOST streams65576/65577 map to CLIENT1/CLIENT2 by bidirectional byte counts and
hashes. From H03:40:09.656 to14.657, each HOST TX and RX grows by exactly6;
consumption remains2858/2424. CLIENTS consume the request and send one reply,
with final queues0. Original framed bytes are:

```text
HOST -> each CLIENT: 00 04 04 dc 0b 00
each CLIENT -> HOST: 00 04 04 00 0b 00
```

Incremental FNV-1a checks on both CLIENT directions match all recorded post-hashes;
opposite endpoint final byte/hash pairs match exactly. HOST unread queue heads
were not directly dumped, but original body events, exact six-byte deltas and
hash chain corroborate the response identity. No loss or duplicate reply is
required to explain the observed stream.

| Endpoint | Last actual main sample, not publication | State |
|---|---|---|
| HOST0 | 03:40:24.589680 | `4a6ab0`, phase11, current peer1; VM owner7745952/main `4f7fa0`, depth1,3 contenders, hold14835.70ms; native clock24678/deadline27238. |
| CLIENT1 | 03:40:25.582740 | `4a6b87`, phase7; VM owner7745944/main, depth1,2 contenders, hold15683.22ms; clock24982/deadline40342. |
| CLIENT2 | 03:40:23.395060 | `4a6b87`, phase7; VM owner7745952/main in its separate instance, depth1,2 contenders, hold13502.38ms; clock24589/deadline39949. |

Current HOST receiver139431408 has wake7298/readmitted7297, stage3. HOST native
clock, consumption2858/2424 and recvCalls948/819 remain fixed across fresh later
snapshots. CLIENT request word is already0 after11 and there is no request7
on the wire from HOST. All native ACK/gate arrays remain0 at the final waits.

`experiments/net4e13b/admission.h:7–8,24–26` authenticates HOST11 **only at N2**.
The shared original CALL is wrapped, but its N3 scope is invalid; the pending
policy rejects context and cannot borrow another scope. Final HOST
`net4e13b.rejected[1]=46,431,559`, calls/returns0, is consistent with this explicit
denial. This is not a `connection` retirement-credit rejection. Separate D5B
callback counters show HOST ACK11 publications0 and CLIENT request11
publications1 each. Native original sends prove the replies despite scoped
reply counters not covering an invalid/unregistered11 scope.

Thus the first missing progress is **HOST recv/dispatch/callback11 -> ACK
publication**, prevented by main-thread VM ownership. Its instrumented34/34
does not include this invalid N3 HOST11 call. CLIENT counts28/27 and31/30 include
their new pending Finish7 and earlier history; those totals are not loss counts.

#### A's second boundary and verdict limits

`experiments/net1/barrier_admission.h:20–39,151–182` registers bilateral
`4c556e(120,7)`, but actual admission still requires original count exactly2.
The N-player Loading policy has no Finish7 rule. Both current CLIENT7 holds
already demonstrate no N3 handoff; HOST has not yet emitted request7.

Consequently **HOST11 alone must not be promised to complete Race Results**.
After its correction, genuine request7 may expose the CLIENT7 readmission
boundary; HOST7 also needs its own audited execution/guards. Later conditional
results34/35 and Summary33 are separate original paths, not reached by this
HOST. Do not add any of these by analogy or claim their failure from absence.

The safe next candidate is HOST/N3/action3 `4c594c(20,11)` only, with paired
original-barrier tests before integration. Finish7 N3 must be addressed through
its separate demonstrated context and native request/ACK order, not by changing
all legacy `count==2` checks. This verdict is independent of complete results
acceptance and does not relax the stable N2 HOST11 implementation.

### B — Restart: action2 / barrier10 before input5

#### Chronology and original route

| Endpoint / measured time | Observed native operation |
|---|---|
| Around03:43:33.928–33.946 | Original initial input5/6 completes on all three endpoints. These earlier calls are not Restart's later5. |
| HOST43.239580–43.261240 | Runtime8 target279; two original ACK8s consumed, native return and pause activation. CLIENT1 activates pause43.252040, CLIENT2 at43.259860. |
| HOST46.354240 | Native barrier entry EAX20/EDX10 with coordinator ESI2; original call `4c58cc`. |
| HOST46.354260 | Original request body `04dc0a00`. |
| CLIENT2 46.356860–46.357280 | Request10 callback/publication; `(20,10)` call, response `04000a00`, native epilogue. |
| CLIENT1 46.364180–46.393340 | Same original10 processing, response and return. |
| CLIENT2 46.368080; CLIENT1 46.406560 | New `4c6429 -> (90,5)` input initialization calls; no native return before download. |

Final native event JSON: log9 line108, log8 line88, log7 line100. The original
HOST CALL is **10**, not5. `4c58d1 -> 42d800` and action2 return at `4c58d6`
are not reached. Therefore no post-pause HOST5 call is expected yet.

Original action2 handling `4c4c64..4c4c9e` clears pause, sets world-exit and
restart flag `7d3698=1`. After the world returns, `4a3690` tests that flag at
`4a3787`, performs its original preparation and calls `4c63f0` at `4a37de`.
That function calls input-begin5 at `4c6429`, initializes the eight original
input rings and four initial entries, then calls input-end6 at `4c64c8` before
reenabling input. CLIENTS reach the first5; HOST is still before action2 return.
No call/ACK/state needs to be invented to explain this asymmetry.

#### Transport, execution and cause

HOST streams65578/65579 correspond to CLIENT1/CLIENT2. Each CLIENT's pre-action
snapshot plus its post-action snapshot differs by one six-byte frame per
direction, with both incremental hashes matching:

```text
HOST -> each CLIENT: 00 04 04 dc 0a 00
each CLIENT -> HOST: 00 04 04 00 0a 00
```

HOST final RX2728/2294 equals opposite CLIENT TX and hashes; consumed2722/2288,
queued6 each, recvCalls897/768 stay unchanged. CLIENT request10 publication is1
each; original response/epilogue is captured once each. HOST ACK10 publication
is0; callback/request accounting that omits10 must not be read as no CLIENT
callback. There is no transport evidence of a sent HOST5 after these responses.

HOST last actual main measurement **03:43:56.191680** shows `4a6ab0`, expected10,
current peer1, owner7745952/main, depth1, **4 contenders**, hold9835.22ms,
clock7524/deadline10083. Current receiver135813808 is stage3, wake2047 versus
readmitted2046. The older receiver's earlier stage4 is stale history.

CLIENT1 waits5 at `4a6b87`, but its native clock advances7651 ->8302 between
fresh samples, with short measured VM holds. CLIENT2 similarly advances7631
->8281. Their transport queues are0 and full later windows dispatch640 timer
callbacks. This is an unsatisfied downstream native wait, not evidence that
CLIENT5 has retained VM indefinitely or lost a request already sent by HOST.

`4c58cc` has no explicit admission scope/rule in the current generated profile.
It is absent from the stable rule table, N-player Loading rules and Runtime8/
Continue policies. The completed Runtime8 scope has already exited and cannot
authorize this call. HOST13/13 therefore counts completed **instrumented** calls
only; it says nothing about the uninstrumented pending10. CLIENT14/13 includes
the later registered5.

Verdict: safe to implement a **new, exact HOST/N3/action2/10 scope**, contingent
on native paired tests and existing guards. Do not reuse HOST9/Runtime8 scopes,
admit arbitrary phase10 callers, modify CLIENT5, skip5/6 or alter ring cursors.
Successful10 would only establish the next boundary, not a working restart.

## Comparison, remaining evidence and minimal next work

| Question | Finding |
|---|---|
| Shared earlier dependency? | Same main-owns-VM / receiver-needs-VM mechanism, at different native HOST action barriers11 and10. Runtime8 has returned in both. No shared pre-Runtime8 failure demonstrated. |
| Action3 versus action4 | A is3/11 (Race Results), not4/32 (menu return). Action5 also uses11 at a different callsite and must remain excluded. |
| Native phase7 versus phase5 | A7 tears down the input critical resource after exiting the world. B5 begins input-ring initialization for restart. Neither is the initiating menu action. |
| Clock/render/input symptoms | Fresh full late windows have worldUpdate n0, presents0 and GL requests0 on all machines. A timers stop on all; B HOST timers stop while CLIENTS retain640/5s. Main native waits plus ownership, not music or repeated clock publications, establish execution blockage. The native128Hz clock is distinct from racing simulation/HUD progress. |
| Locks / E11 hypothesis | `guest.cpp:wait` sets stage3 after releasing the transport mutex, immediately before VM reacquisition. This identifies the relevant wait. Ordinary input/TCP-CS ownership is not dumped, so no complete CS wait graph is claimed; E11's speculative opposite-order lock cycle is unnecessary to explain these explicit HOST waits. No FIFO bypass defect is demonstrated. |
| N2 stable comparison | N2 has explicit HOST11 and bilateral Finish7 admission; N3 does not inherit them. Restart10 is unregistered even in the inspected N2 table: no N2 Restart capture is supplied, so do not claim it was previously validated or that this gap affects only N3. Keep existing N2 behavior intact. |
| Packet/callback integrity | Eight frame-hash transitions and four endpoint stream matches pass. CLIENTS reply once; current HOST ACKs are neither published nor consumed. No duplicate ACK or packet loss is evidenced. |
| Effect of L | Relevant sessions are all-active N3; L's one-retirement alternative does not explain these blocks. No modification to Runtime8 or retirement predicates is justified. |

There is enough evidence for the **two primary HOST causes**; another generic
Safari reproduction is unnecessary to locate them. Initial launch/earlier UI
history is omitted, and later completed results/restart flows cannot be inferred.
No new instrumentation is required before designing the following bounded tests:

1. Separate paired native N3 reproductions for exact HOST11/action3 and
   HOST10/action2. Reuse original messages/callbacks, retain the old-policy block,
   and verify two actual reply consumptions/publications/ACK clears and native
   returns. Exercise opposite peer arrival orders, no duplicate ACKs and all
   rejection guards. A full-world action remains outside NET-4E15 coverage.
2. Any later implementation must bind explicit caller/action context before ESI
   becomes the peer index, exact PC `4a6ab0`, timeout/phase, N3/HOST0, original
   session/provider/topology/cancel/mode, unchanged ordered membership, validated
   unique mapped remote records, both live/ungated, original arena live2,
   current peer1/2 with unsatisfied native ACK, actual VM owner/depth1 and real
   contenders. Keep graphics withdrawal, FIFO, CPU/stack and cancellation paths.
   Preserve N2 policies and exclude CLIENT roles, action5, other sites and counts.
3. Audit/test Finish7 N3 separately before promising A's full results flow.
   Existing Loading5/6 can validate B's subsequent input components, but do not
   validate its complete restarted world. Do not expand34/35 or other phases
   merely because they may follow.

For subsequent acceptance only, bounded passive witnesses should cover exact
HOST10/11 entry/action, per-peer request/callback/ACK publish/consume, native
continuations `4c58d1`/`4c5951`, and first following7 or5/6. Record current VM
owner/depth/contenders, cancel/identity and last original continuation; reuse
existing immutable/limited logs. Do not reset native counters, reparse/consume
TCP for diagnostics, add timers or trace every loop iteration. If a later
ordinary-lock stop occurs, then capture those actual lock owners/waiters; do
not assume it here.

## Audit checks and preservation

Private evidence: `local/net4e12m-review-v1/`, including original ZIP bytes,
input fingerprints, parsed rows, deduplicated events, PE disassembly/action
table, transport proofs and offline assertions. Five relevant current policy/
predicate hashes match the served L manifest. Reported diagnostic drops and
immutable overflow are0; finite rings and omitted early history remain explicit
limits. Final download rows are not mistaken for fresh native samples.

No harness, build, browser, automated race or functional regression suite was
run for this read-only audit. No ACK, packet, state, callback or return was
fabricated. Only this report is newly versionable. All **114 protected
artifacts**, **eight foreign files**, additional previews including L and all
preexisting nonignored files remain unchanged. No production/admission/VM/
protocol/save change, preview, cleanup, commit or push.
