# NET-4C — Native Client-Server race synchronization for N machines

## Decision and scope

**The first observed three-machine stall is a VM-retention/admission mismatch.**
HOST remains in the first original readiness barrier while both CLIENTS have
answered it and entered the second readiness barrier. HOST's receiver has
transport data but cannot reacquire its VM. The active compatibility policy
explicitly requires exactly two machines, so it grants no handoff in this
three-machine session. FIFO cannot admit contenders until the owner releases.

This establishes the **first blocked stage**, not completion of an N-machine
race or sufficiency of a future admission change for every later phase.
Connection-to-machine ACK publication with three machines has not executed at
that blocked stage. It must be demonstrated rather than assumed from transport
counts. No production correction, VM admission, instrumentation, harness,
preview, browser session, race, build, commit, push or cleanup is introduced here.
Only this report is added; ignored read-only analysis is in
`local/net4c-review-v1/`.

Recommended NET-4D: an **N-VM native component harness**, with a single bounded,
caller-authenticated candidate policy used only by that harness first. Prove
per-peer request/reply/ACK/consume paths for N=2,3,4,8 before production changes.
Do not implement a browser barrier or add an exception per machine/identifier.

## Evidence ledger

* Published base remains `port-web`,
  `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`. Pending NET-4A/4B/FIX and eight
  unrelated files are preserved.
* Original Modern executable SHA-256:
  `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
  Existing translation is
  `build/modern-glide3-game-generation-1080-v1/nfs3hp.*.cpp`.
* This audit independently compares **4,422 unique instruction-byte records in
  46 relevant functions**, all **26 direct barrier CALLs** and the19-entry EA
  callback table against the original PE: zero mismatches. Source anchors below
  are native PCs; generated line numbers apply only to that pinned generation.
  This is targeted binary verification, not execution of every branch.
* Reused native map: [NET-2G](net2g-synchronization-map.md), qualified by later
  [NET-2Q](net2q-multiplayer-validation.md), [NET-2R](net2r-hot-pursuit-client-barrier7.md),
  [NET-2S](net2s-host-race-summary-barrier33.md) and
  [NET-3A](net3a-early-quit-barrier32.md). Historical statements that a later
  two-machine phase had not yet run are not its current acceptance status.
* [NET-4A](net4a-three-endpoint-transport.md) proves tested three-endpoint
  transport in Node/WASM. [NET-4B](net4b-three-player-lobby.md) proves native
  three-machine session join/leave/rejoin in its harness; its frontend player
  builder was explicitly outside that harness. The user now confirms successful
  **three-Safari lobby, including leave/rejoin**. The attached logs additionally
  show coherent real player records. No successful three-machine race is claimed.
* No additional N-machine harness is run in this audit. Previously passing
  two-machine barrier tests and three-machine lobby tests are reused at their
  actual coverage boundaries, not relabeled as N-race tests.

Three complete Safari logs were read, all from
`nfs3-net4b-lobby-startup-fixed-preview-20261111T225223Z`:

| Log suffix | Lines | SHA-256 | Native identity at Start |
| --- | ---: | --- | --- |
|`browser-log-4.txt` |957|`87395f2ae0ef519296b50742e0a16ca047e09a4cf89bc26e2b17d54f5e6fbc7b`|HOST, hostRole1, local machine0, player HOST |
|`browser-log-5.txt` |1071|`57868c6a081d80f2fde30d309b9d2126dedabf1471fa297d9288ae54566a472e`|CLIENT1, hostRole0, local machine1, player Client1 |
|`browser-log-6.txt` |978|`de1b236f50680293553e6ddf16fc84330e24e156e3d5d0ff1ad0fc86048f3d8f`|CLIENT2, hostRole0, local machine2, player Client2 |

H/C1/C2 line references below refer to those full original files, not excerpt
renumbering. Final exported objects have a textual `fresh=false cachedForMs=...`
suffix: the parser decodes the JSON prefix. Repeated exports are not independent
native events. Final transition snapshots are approximately1,797/3,763/214ms old
at download respectively. Embedded native `ms`/`monotonicMs` and per-thread
sample times establish local progress; publication/download times do not.
Cross-document timestamps are used for chronology with matching byte witnesses,
not as calibrated one-way latency measurements.

## Compared Safari chronology and first divergence

Before Start, all three have native topology1 (Client-Server), machineCount3,
slot-to-machine mapping `[0,1,2,-1,-1,-1,-1,-1]`, and the same three populated
96-byte player records: HOST, Client1 and Client2. Shared session bytes agree
**exactly**, excluding the recipient-local machine word; all40 option bytes and
all eight player records agree exactly. Session hash2938218990 and option
hash2555392601 are additional witnesses, not substitutes for that byte comparison.
All three ready bytes at player+8 are1. Native machine placeholder strings include
two `P 2` labels; equal text is not equal machine identity or a demonstrated
transport collision. Player identities and indices remain distinct.

| Embedded time, UTC 2026-11-11 / original lines | HOST | CLIENT1 / CLIENT2 |
| --- | --- | --- |
|23:06:58.044–.051; H final lobby history, C1/C2 corresponding histories | Publishes native participant refresh before Start. | Both receive HOST record through the native type3 handler. This is session/player evidence, not a fabricated browser roster. |
|23:06:58.059000; H912 | Scope enters original callsite`49acb1`, `(60,1)`. | — |
|23:06:58.060280–.060500; C1 1022–1023 | Native request has reached CLIENT1. | Original`4a6c40` callback and`4a6ccd` request1 publication. |
|23:06:58.064200–.064380; C2 920–921 | Native request has also reached CLIENT2. | Same original callback/publication for CLIENT2. |
|23:06:58.082180–.082900; C1 1024–1030 | Still in its first barrier, waiting peer1. | CLIENT1 publishes a98-byte framed player refresh, enters`49acb1`, consumes request1, sends the original6-byte framed reply, reaches`4a6c38`, exits the first scope, and enters`49acc0 (30,1)`. |
|23:06:58.092740–.093280; C2 922–928 | Still in its first barrier. | CLIENT2 follows the same native path and enters the second call. Its98-byte refresh and6-byte reply reach HOST stream65537 at H915–916, with the reply payload hash matching the sender. |
|23:07:01.977–17.217; H922/931/940/949 snapshots | Fresh PC`4a6ab0`, expected1, ESI1. Native clock17109 never advances; deadline24789. VM depth1,3 contenders; hold grows3,918→19,158ms. | Both clients are already waiting for the **second invocation** of ID1, not failing to answer the first. |
|C1 latest sample23:07:17.02054; C2 latest23:07:22.16786 | No original ACK1 callback/publication/consumption has executed on HOST. | PC`4a6b87`, request word0, expected1, depth1 and2 contenders. C1 clock16424/deadline20264; C2 clock16219/deadline20059 remain fixed. Holds18,938/24,075ms respectively. |
|Final summaries H954–955, C1 1068–1069, C2 975–976 |1 call,0 exits,0 handoffs; ACK-consumed0; all ACK/gate slots0. |Each2 calls,1 exit,1 type4 callback,0 handoffs. Original first-call consumption and native return are explicitly recorded. |

All three report zero timeout/inactive/cancel outcomes and zero barrier diagnostic
drops. Sampled poll counts at the last native pending observations are
31,801,345 /31,424,513 /38,600,705. These count instrumented pending-loop visits,
not CPU cycles, network calls or distinct frames. VM hold and per-thread waits
can overlap and must not be summed as exclusive time.

`49acb1` and`49acc0` are **callsites**, not the current waiting PCs. Native session
phase DWORD3, observer `pause-admission.phase=1` (outside race), barrier ID1 and
machine index1 are separate namespaces. None means the same state.

### Per-connection transport correlation

Final coherent transition snapshots contain these established, error0 streams:

| Link identified by both directional totals **and** FNV byte-stream hashes | HOST TX / CLIENT RX | CLIENT TX / HOST RX | HOST consumed / queued | CLIENT queued |
| --- | --- | --- | --- | --- |
|HOST65538 ↔ CLIENT1 socket7 |987 / hash3406253888 |300 / hash1675092287 |196 /104 |0 |
|HOST65537 ↔ CLIENT2 socket4 |1897 / hash2202764555 |496 / hash3143276765 |392 /104 |0 |

The links cannot be inferred from socket ordinals or browser-opening order:
leave/rejoin has changed handle history. The matching totals/hashes provide
cross-endpoint stream correlation. FNV is a diagnostic witness, not a
cryptographic proof of arbitrary payload equality or a raw queue dump.

Each pending104-byte increment consists, by sender ordering/native call path,
of a98-byte framed player publication followed by a6-byte barrier response.
C1's6-byte send is at line1027, C2's at925; both hashes are1032427787. C2's
actual HOST queue record H916 has that same length/hash. The response lies
between original request consumption and original return, whose only reply send
is`4a6c33`. Identification therefore uses **native control flow, matching events,
byte deltas and hashes**, not the number104 or6 alone. No raw queue bytes are
claimed to have been captured, and unspecified padding is not normalized.

HOST's receiver (`entry4df730`, host thread135608296) ends at transport wait
stage3:4030 wakes versus4029 VM readmissions. HOST main (`entry4f7fa0`, host
thread7493784) owns that VM at the pending PC. C1/C2 receivers also end at stage3,
with1987/1986 and2980/2979 wake/readmit counts. HOST readChecks/recv counts for the
two streams stop while their received bytes grow. `dead=0`, no stream error,
empty client queues, and matching bidirectional totals do not support loss or
misrouting as the first failure. They do not certify future traffic under load.

**Demonstrated first divergence:** CLIENTS have consumed/replied to the first
request; HOST cannot execute the receiver callback to publish either per-peer
ACK. CLIENTS then legitimately await HOST's next request. All original clocks
need scheduling opportunities too, so deadlines do not expire. This is VM
retention, not evidence that FIFO serves tickets out of order or that the
CLIENTS need an invented global completion message.

**Remaining precision limit:** no logged raw pointer→native machine→TCP handle
map independently proves every live connection-table entry. HOST ESI1 and the
original table semantics identify the expected logical peer; the transport
pairs above identify byte streams. An N harness must check that these identities
meet at`4a6650`/`4a6c84` for every peer. A successful controlled release with the
full three-way ACK path has not been run in this audit. It is the minimal causal
sufficiency test for NET-4D; another generic Safari reproduction is unnecessary.

## Native participant and connection model

| Data / consumers | Meaning and bounds |
| --- | --- |
|`7a2276`, word; read as high word of`[7a2274]` | Native machine count N, bounded by original session capacity8. This is not a socket ID or necessarily the number of all racing objects. |
|`7a2278`, word | Recipient-local machine index. HOST0; remote machines occupy the original session's current indices. Rejoin may reuse/reorder slots. |
|`7a2214`,124 bytes;`4a66c0`/`4a68d0` | Native session record, eight11-byte machine names and other native fields. Topology at offset120; per-recipient index at100. String equality does not imply identity equality. |
|`7a227a`, eight signed words | Player-slot→machine mapping. `4a6690` searches eight slots and returns the first matching slot or-1. `49abd0` requires each current machine to map to a ready player. Do not derive this mapping from relay endpoint IDs. |
|`79f5f0`,8×96 bytes | Native participant/player records, names, ready/car/options fields. Distinct from machine and connection records. Initial N tests should use one human per machine; this audit does not certify local multiple-player combinations. |
|`7a22e8`, seven108-byte HOST remote records | Original connection slots; live check at+36. `49efb0`/`49eae0` use free slots; `4a66c0` builds the current machine→connection pointer table`7a21f0`. Native connection-slot order and machine indices can change with join/leave. |
|`7a21f0 +4*m`;`4a6650` | HOST machine→connection; reverse lookup scans remote machine indices1..N-1. Unknown connection returns-1 and its ACK is not published. CLIENT sends through its existing HOST record at`7a22e8`. |
|`7a22ba +2*m` | HOST's per-machine ACK word. One cell per peer, not an aggregate ACK count. Callback resolves the actual source connection before writing it. |
|`7a22ca +2*m` | Native peer gate/removal status. HOST initially skips nonzero gates or inactive connections; disconnect paths and native type14 distribute gates. Preserve native decisions rather than requiring every once-connected browser forever. |
|`7a229c`, word | CLIENT's single pending request cell, not an N-sized ACK array or a browser promise queue. Original HOST sequencing and TCP ordering govern reuse. |
|`7a22e4`, DWORD;`7a22e0`, DWORD;`7a22da`/`7a22dc`, words | Topology, session state, HOST role and cancellation respectively. Native barriers may return for cancellation/no session without a successful ACK exchange. |

Native capacity8 is a table/descriptor fact. It does not prove relay8, eight
browser memory budgets, eight active racers at full quality, or every optional
mode. `6fd514` and the input-ring player indices are consumed by race logic;
they must not be replaced with WebSocket endpoint count. Opponents/AI, local
machine, player, socket, connection slot and resource-loop index are distinct.

## Common native barrier algorithm for N

Verified anchors: `sub_4a6a10` (`.27.cpp:12980`), `4a6c40` (`:13560`),
`4a6650` (`:11859`), `4a60e0` (`:10260`).

1. Caller passes timeout argument in EAX and expected ID in EDX. The prologue
   saves it at`[EBP-4]`. Deadline is native clock`79c1a4 + (EAX <<7)` when the
   shifted duration is nonzero. This is the native128Hz clock, distinct from
   world/HUD64Hz ticks. No timestamp is synthesized or rescaled here.
2. HOST calls`4a60e0(0,payload,4)` at`4a6a74`. In Client-Server mode EAX0 means
   original broadcast across live remote records, not the local machine. Payload
   is type4, one unspecified padding byte, a little-endian16-bit ID. `4f7030`
   adds the original two-byte big-endian length4. No new message type is used.
3. HOST scans **m=1..N-1**, using the current native count/table. At`4a6a89..9f`
   an inactive connection or nonzero gate is skipped and its ACK cell cleared.
   Otherwise HOST waits at`4a6ab0` for that peer's cell to equal the ID.
4. HOST receiver executes original framing/dispatch→`4a6c40`. `4a6650` maps source
   connection to m;`4a6c84` publishes the ID into that peer's ACK cell under the
   native critical section. ACKs may arrive out of peer order. Earlier/later
   peer cells must remain independent while the main thread checks one peer.
5. Matching HOST wait rechecks under the original critical section, clears the
   matched cell at`4a6b60`, increments ESI at`4a6b74`, and examines the next peer.
   One global deadline EDI is retained for the call; it is not reset per client.
6. CLIENT waits at`4a6b87` for request word`7a229c` to equal the saved ID.
   `4a6c40 →4a6cc7` publishes HOST's received request. The matching main branch
   rechecks under the original critical section, clears it at`4a6c12`, replies
   through its HOST connection at`4a6c33`, then returns. It does **not** wait for
   the other CLIENTS or HOST's final return before entering its next call.
7. HOST returns only after its native peer loop completes, or through original
   cancellation/closure/deadline paths. A native timeout can send tag4/ID12 and
   remove a peer; CLIENT interprets ID12 as cancellation. Type12 result messages
   are a different contract. Common return`4a6c38` is not Boolean success.

Thus HOST waits on a **set of per-peer conditions, visited sequentially**,
not one ACK total and not an extra global browser barrier. The first/second
readiness calls both use ID1; callsite/ordinal distinguish them locally. Do not
add a wire generation number, fabricate ACKs, or mistake a cleared consumed
word for a missing response. Request publication and ACK consumption must both
be observed to classify success, timeout, removal and cancellation correctly.

`4e7630(0)` is a native scheduled-callback pump, not host VM release. The
single receiver worker can multiplex all remote streams but still needs this
process's VM to run EA callbacks. One correct release may admit several
contenders; it must not be treated as exactly one packet or one guaranteed ACK.

## Phase map and all26 native callsites

Original direct calls occupy12 functions. The active compatibility rule table
covers20 sites; six are not currently admitted. `S` below means current scoped
site, still **denied for N≠2**; `—` means no active admission rule. A site being
listed here does not authorize adding it. Role/branch labels come from native
control flow, not a suggested new protocol. EAX values are original arguments.

| Phase / IDs | Caller / exact CALL PC | EAX; role / native condition | Current coverage |
| --- | --- | --- | --- |
|Ready/start1, first |`49abd0 /49acb1`|60; both after original ready/mapping checks; CLIENT already has request1 |S |
|Ready/start1, second |`49abd0 /49acc0`|30; both, after first call |S |
|Car source`15+i` |`49bab0 /49bb07`|60; HOST,0≤i<N |S; caller index currently<2 |
|Car source`15+i` |`49bab0 /49bb83`|60; CLIENT,0≤i<N |S; caller index currently<2 |
|Car redistribution`23+i` |`49bab0 /49bc3b`|60; HOST,0≤i<N |S; caller index currently<2 |
|Car redistribution`23+i` |`49bab0 /49bc5c`|60; CLIENT,0≤i<N |S; caller index currently<2 |
|Resource completion31 |`49acd0 /49acea`|30; both after whole`49bab0` |S |
|Scene13 |`474ca0 /474cae`|60; both when the native scene branch is taken |S |
|Config begin3 |`4c5e80 /4c5f05`|90; native network-configuration branch |S |
|Config end4 |`4c5e80 /4c5f9e`|30; after original type5 configuration transfer |S |
|Input begin5 |`4c63f0 /4c6429`|90; native network ring setup |S |
|Input end6 |`4c63f0 /4c64c8`|60; after ring initialization |S |
|Runtime8 |`4c55a0 /4c56c7`|30; both after agreed nonzero input cursor target reached |S; extra cursor/state guards |
|Continue9 |`4c5720 /4c588d`|20; HOST native control action1 |S |
|Continue1 |`4c5720 /4c58af`|20; HOST after native queue/reset work; EDX1 preserved |S |
|Continue9 |`4c5720 /4c59f0`|20; CLIENT request9 branch |S |
|Continue1 |`4c5720 /4c5a0c`|20; CLIENT counterpart after queue work |S |
|Control10 |`4c5720 /4c58cc`|20; action2/shared CLIENT request10 path |— |
|Early Quit32 |`4c5720 /4c590c`|20; HOST action4 or native CLIENT request32 branch |S **HOST only**, ESI4/mode guards |
|Control11 |`4c5720 /4c594c`|20; action3/shared CLIENT request11 path |— |
|Control11 |`4c5720 /4c5991`|20; action5/cancel path |— |
|World teardown7 |`4c5560 /4c556e`|120; both original teardown orders |S; HOST/CLIENT support from NET-2P/R |
|Summary exit33 |`44e4c0 /44e4f4`|40; HOST under native mode/session/cancel checks |S HOST |
|Summary exit33 |`441040 /4415d1`|40; CLIENT only after request33 present |— |
|Results begin34 |`4c7ea0 /4c7ed7`|90; guarded results-transfer branch |— |
|Results end35 |`4c7ea0 /4c7f77`|90; after original type12 result rows |— |

### Startup expansion and sideband contracts

When all known conditional setup branches are taken, the native successful
sequence is:

```
1 -> 1 -> (15+i, i=0..N-1) -> (23+i, i=0..N-1)
  -> 31 -> [13] -> [3 -> 4] -> [5 -> 6]
  -> original input buffering / world loop / countdown / race
```

`49abd0` checks count≥2, machine→ready-player mappings, pending joins and dirty
state, then clears eight peer gates before the calls. HOST stops accepting new
join requests through its original state; do not reopen admission mid-loading.
`49bab0` (`.25.cpp:10640`) loops over **machines**, including index0. Phase15+i
is a checkpoint for the resource owner indexed by i, but its HOST barrier still
needs replies from **all currently eligible remote machines**, not just i.
The same applies to23+i. For N=8 those ranges are15..22 and23..30, without
colliding with completion31.

Car metadata/chunks use native **message tags**15/16 and17/18 via`49b800`,
`49b9b0`, `49b3e0`, `49b470`, `49b500`, `49b520`, `49b540`, `49b5f0`.
Transfers are conditional on actual car/resource comparisons; native failure,
byte completion, file sizes and decoding are distinct from type4 ACK waits.
Passing a resource barrier alone does not prove a downloaded car is usable.

`4c5e80` sends the original0x890-byte configuration from`6fd39c` in type5 chunks
(up to208 data bytes). `4c6080` advances its original copy cursor. Barrier4 is
not proof of exact copied bytes unless ordered type5 delivery/copy is checked.
Native conditions for this pair include the original mode/connection branches
in`4a33f0 →477f60`;13 is likewise conditional on scene/load mode. The bracketed
rows are not declared mandatory in every game mode.

### Post-load phases are not all the same barrier

| Phase | Native mechanism / dependency | Evidence and remaining risk for N |
| --- | --- | --- |
|Input setup / countdown |`4c5520` creates input critical section;`4c63f0` initializes eight potential-player128-slot rings, pre-fills four slots, initializes credit`560104=3`, runs5/6, then enables original production. `48f550 →48fa10 →4c60c0` supplies native controls. | Binary-established; no three-machine execution in these logs. Countdown is not an extra identified type4 CALL. Observer uses start flag`7d3680`; world`7d3684` and displayed lap clocks require their native consumers. Leaving6 or displaying a scene does not prove countdown/gameplay progress. |
|Client-Server race input |HOST`4c60c0/4c6870` collects controls and sends a33-byte type6 payload. CLIENT sends its native6-byte type6 payload; on HOST`4c61e0 →4a6650 →4c66a0` uses the actual connection's machine identity. CLIENT receives the HOST pack and uses`4c6530` for the native player slots. | Different from type4 barriers. Preserve original buffering, cursor math, repeated-input behavior and ordering; do not fabricate inputs or equate endpoint count to race-player indices. N-VM tests must verify all original producers/consumers. |
|Input credit / world step |`4c6ae0` bounds producer lead;`4c67a0` consumes a slot, clears ready state and advances`7d5714`. `4c4e40` derives its native target using credit`560104`, then conditionally invokes actual world step`4c48d0`. | Original lockstep/credit logic, not a browser frame barrier. A missing peer, full ring, callback starvation and CPU/render overload are distinct diagnoses. Native64Hz world/HUD time and128Hz barrier clock must not be mixed. |
|Esc / runtime coordination8 |`4c4de0 →4c55a0`, original type8 submessages and a shared target`7d36c8`; only when cursor is reached does`4c56c7 (30,8)` execute. Afterwards native queue cleanup and callback wait`4c56dd..4c56ed` through`4f0100`. | Two-machine Esc path validated previously. Extra callback wait is a different predicate/PC: no blanket admission is justified there. Existing Runtime8 guards require matching nonzero cursor fields and consumed cursor, independently of machine/resource indices. |
|Continue |Native control action1 / CLIENT request9 paths execute9→queue reset→1, then original resume flags and world loop. Type8 handler`4c5b00` can also publish request9 directly. | NET-2M/3 two-machine acceptance; N behavior not observed. Do not require all request publication to originate solely in type4 callback. |
|Other controls10/11 |`4c5720` actions2/3/5 and matching CLIENT request paths; type8 handler`4c5b00` can publish request10/11 and HOST per-peer ACK11. | Binary-known but not admitted or newly validated. These sideband publishers matter to future diagnostics; an EA-type4-only witness is incomplete for these actions. UI names not assigned without evidence. |
|Early Quit |HOST action4/CLIENT request32 at shared`4c590c`, original object-status updates, queue work, then teardown7. | NET-3A accepted for two participants. Current32 admission is HOST-only, not authorization for every shared CLIENT branch; CLIENT32/other waits require separate evidence if they actually block. |
|Finish / loss / disconnect |`4c5560` runs7 then disables input/deletes the original input critical section. Early CLIENT teardown before HOST request7 is a proven two-machine order (NET-2R), distinct from normal finish. `4a6470`, `49ecf0`, type14`49edb0` and native cancel/closure paths alter gates/session membership. | Test every peer position and closure order. Do not freeze a startup membership set or synthesize ACKs for absent peers. HOST's initial eligibility gate check and its subsequent pending-loop live/cancel/deadline checks are not identical; races during removal need component tests before generalizing a guard. |
|Result data34/35 |`4c7ea0` guarded branch requires`[6fd50c]!=0` and`[6fd3b0]>1`; it sends0xc4-byte type12 rows (0xc0 data bytes), HOST may publish extra rows, callback`4c7f90` copies/rebroadcasts. | Not proved to run in every normal network finish; exact live mode guards must be observed. No current admission for34/35. Presence in code does not authorize widening policy or equate it to the previously validated summary route. |
|Race Summary / return |HOST helper`44e4c0 (40,33)`, CLIENT menu branch`441040` responds when request33 is present, then original native UI/session cleanup. | Two-machine NET-2S/3 acceptance has scenario-specific limits, including an earlier asymmetric exit. Do not promise common-lobby retention after every Hot Pursuit loss. N must validate visible/UI session outcomes separately from ACK33 and native returns. |

### EA callback inventory (tags, not barrier IDs)

The original table at`55ecbc` dispatches these19 tags. Existing NET-2G handler
analysis is reused; callback target bytes were reread from the PE in NET-4C.
Auxiliary tag values must not be confused with similarly numbered barriers.

| Tag | Original handler | Relevant responsibility |
| --- | --- | --- |
|0 /1|`4a6df0` /`4a68d0`|Version / machine-session publication |
|2 /3|`49b2b0` /`49b310`|Options / player records and ready data |
|4|`4a6c40`|Barrier request, per-source ACK, ID12 cancellation |
|5|`4c6080`|Ordered native configuration-byte copy |
|6|`4c61e0`|Input records/rings, with topology-specific HOST/CLIENT routing |
|7|`4c4190`|Auxiliary20-byte native state and flag`7a22a2` |
|8|`4c5b00`|Runtime control target; additional request9/10/11 and ACK11 publishers |
|9|`43dab0`|Indexed participant configuration fields |
|10|`42d710`|Native queue submission/forwarding, flag`7a22a8` |
|11|`4c7d30`|Native per-player timing/control history and conditional forwarding |
|12|`4c7f90`|Result row copy/forwarding; distinct from barrier cancellation12 |
|13|`4c7e80`|Native participant-object status update |
|14|`49edb0`|Peer-gate/removal publication |
|15 /16|`49b3e0` /`49b500`|Client-origin car metadata / chunks |
|17 /18|`49b470` /`49b520`|HOST-distributed car metadata / chunks |

No new serialization format, handler, return value or forwarding rule is
proposed. Handler presence does not prove every tag was used in this attempt.

## Compatibility-policy audit

Active source is [barrier_admission.h](../experiments/net1/barrier_admission.h),
with explicit scopes inserted by
[net2i_profile.py](../scripts/net2i_profile.py) and later audited overlays.
The actual NET-4B compiled profile is the preserved NET-3A overlay; dormant
legacy`phase1Admission`/`hostAck15Admission` helpers are not the active policy.

| Existing condition / mechanism | Valid general invariant | Current two-machine assumption / action needed later |
| --- | --- | --- |
|Explicit scope | Application, CPU object, owner host thread, FS/TLS, native frame, audited CALL, kind, EAX and EDX are matched. Invalid inner scopes mask outer scopes. | Keep it. Never read/fabricate x86 return addresses: translated direct CALLs do not generally store them. |
|Indexed resource scope |Expected ID=base+saved caller ECX; saved frame ECX checked at`EBP+12`. |Constructor requires index<2. Future bound must come from validated native N≤8 and that exact machine loop/callsite, not an ID-range-only rule. |
|Session preconditions |Native TCP kind2, phase3, not cancelled, valid held VM. |`machineCount==2` in`admit()` rejects this three-machine run before any handoff. Replace only after N harness proof with verified original table/count relationships, not `N>=3`. |
|HOST pending peer |Must have the expected native pending ID, correct role and live connection. |Current ESI==1, gate`7a22cc`, ACK`7a22bc`, pointer`7a21f4`. Future uses current1≤ESI<N, that peer's native ACK/gate/pointer, with bounded mapped connection identity. Do not always read peer1. |
|CLIENT pending request |PC`4a6b87`, request!=expected, live HOST connection at`7a22e8`. |Structurally one HOST for every CLIENT in CS; no reason to add a CLIENT-to-CLIENT wait. Validate recipient-local index and actual session; allow no invented participants. |
|Runtime8 / EarlyQuit32 |Additional native cursor/state/action/mode checks. |Do not replace these with the resource-index rule or erase role-specific guards while making N dynamic. |
|VM handoff |`guest.cpp::handoffQueuedVm`: real waiting contenders, depth exactly1, graphics release hook, unlock then FIFO readmission. |Already per-process/per-VM, not intrinsically limited to two network endpoints. No reentrant partial unlock, sleeps, clock writes, ACK writes or global yielding. |
|Graphics / CPU lifetime |`WinApplication::unlockContext` calls execution-release hook before unlocking; serialized Glide3 bridge retires pending graphics/ownership. Own CPU/frame preserved, shared native callback changes allowed. |Revalidate native state after readmission; retain no guest pointer/reference across release and never roll back legitimate ACK/cancel/removal changes. Node alone cannot certify GPU retirement. |
|Diagnostics |Exact call/exit counters and bounded milestone history. |16 phase-counter entries cover15/16 and23/24 only.17..22/25..30 are not fully observed; fixed history128 can lose early N=8 events. Counts/returns are not success indicators by themselves. |

The current constructor may count non-indexed calls for N=3, while admission
rejects them on machine count; this explains nonzero calls with zero handoffs.
For resource index2 and above the scope itself is invalid, so later absent
scope/phase counters would not demonstrate absence of native execution.
Callbacks may run on another thread with no caller scope, so their logged
callsite0 must not be treated as an unauthorized native CALL or matched by an
invented stack return address.

## Transport and capacity audit

The current source—not NET-4's historical relay snapshot—has these properties:

* `relay.cjs::createRelay` explicitly accepts maxEndpoints2 or3 only. Default2
  retains legacy behavior. Experimental port8004 uses3, one HOST and several
  CLIENT role records with unique live virtual addresses. N=4/8 are **not
  presently supported** by the endpoint/address profile and must not be claimed
  from the game's original capacity8.
* Native CS topology is a star. Clients connect to HOST; listeners are keyed by
  endpoint IP/port. Each link has a separate local/remote stream mapping and
  directed data/credit/FIN/close state. HOST's seven-link limit is compatible
  with eight machines structurally, but real multi-peer lifecycle tests remain
  necessary. Native listen backlog5 is a pending-accept argument, not a proved
  five-machine session cap.
* Virtual Winsock supports up to64 mapped streams, accept queue8 and fd sets64.
  The native worker walks the connection list and selects several handles;
  accepted sockets and guest handles are independent of participant indices.
* Native framing occurs in EA/TCP code, not the relay.16KiB relay chunks and
  partial nonblocking send/recv must preserve the ordered stream and native
  two-byte frame header. `MSG_PEEK` must not consume or grant credit.
*64KiB outstanding credit is per direction/per stream. A single HOST WebSocket
  multiplexes all its streams; the128KiB WebSocket output guard and256KiB input
  parse-buffer guard are aggregate risks. No observed credit exhaustion, reset
  or queue overflow explains this Start failure;104 pending bytes per link are
  far below64KiB. Do not increase limits or treat TCP backpressure as packet loss.
* Close, half-close, reset, role release and endpoint-address reuse have distinct
  effects. Existing NET-4A tests prove tested three-endpoint isolation, credit,
  disconnect/rejoin and half-close. They do not prove eight-peer fanout, fairness
  under load or original EA peer-loss behavior during a race.

No relay change is justified by the three Safari failure. A future explicit
2..8 transport profile/address allocator is nevertheless required **before**
N=4/8 transport-backed harnesses or Safari tests. It must retain default2 and the
current three-endpoint profile, preserve opaque bytes, one HOST alias, Origin
checks, role serials, stream limits and per-link flow/closure semantics. A raw
Node pipe bypass is not evidence for the actual WebSocket relay.

## General architecture proposal — not implemented

1. **Native participant view, read-only.** At an authenticated barrier boundary,
   read count/local index/topology/cancel state and bounded native mappings while
   holding that VM. Distinguish current peer m from resource owner i, player slot
   p and transport stream. Validate count2..8, index bounds, mapped pointers and
   actual native live/gate/request predicates. Respect removals and reread after
   readmission. This is not a second JS membership list or a frozen all-browser set.
   The generalized contract is for native topology1 (Client-Server). Preserve
   the existing two-machine topology0 behavior separately; do not silently remove
   it or admit topology2 under a CS predicate. Topology, not a blanket N>=3 rule,
   determines the native routing contract.
2. **One scoped pending-wait rule family.** Retain the20 existing audited CALL
   contexts and their specialized Runtime8/action guards. Replace fixed count,
   caller-index and HOST-peer1 reads with the native relationships above only
   after harness proof. Both verified pending PCs stay the only hook points.
   Do not add a row per machine, IDs17..22, or `N>=3` escape paths. Six other
   native CALL sites remain outside production permission until independently
   required, audited and tested; shared CLIENT branches do not gain permission
   solely by sharing a PC.
3. **Existing handoff unchanged.** Only a genuinely pending original wait,
   correct ownership/depth1 and real VM contenders authorize safe graphics
   retirement→release→FIFO readmission. Native code, not the adapter, publishes
   requests/ACKs, advances peers, expires deadlines and returns. No extra frame
   barriers, forced returns, reordered packets, input substitution or pacing.
4. **N-aware witnesses before wider activation.** Diagnostic-only per-callsite
   ordinal/phase, resource i, waiting peer m, local machine, native connection,
   source callback mapping, frame/TLS, VM owner/depth/contenders and outcome.
   Add per-peer ACK/request/consume counts for IDs1..35, bounded event windows
   and current-session identity snapshots. A diagnostic ordinal must never enter
   the wire protocol. Capture first rejection reason once per wait (e.g.
   machine-count guard) rather than logging every failed poll.
5. **Separate transport and race gates.** Extend/test explicit endpoint capacity
   in a transport-only increment for N=4/8. Prove native barrier compatibility in
   the harness, then native load/input controls, then Safari startup/lifecycle.
   Do not bundle new car/resource support, buffers, graphics, clocks or physics.

The existing logs already identify the first VM dependency, so **no new
instrumentation or manual reproduction is needed to reach this decision**.
For the future N harness the missing measurement is specifically the complete
source connection→machine→ACK cell→matching HOST consume path for peers2..7,
including callback ordering and membership change. Aggregate rejection/byte
counts alone cannot prove it. Counters must remain bounded (at most8 peers and
35 IDs), no per-triangle log or new timing/synchronization in the render path.

## Proposed N-VM harness and acceptance matrix

The old [NET-2H harness](net2h-paired-native-barriers.md) has two processes and
an explicit established-session fixture. Its original callbacks/whole barrier
are real, but native lobby/resource/UI guards were not executed. That is useful
ABI/component evidence, not permission to fabricate N session/ready records.
The [NET-4B harness](net4b-three-player-lobby.md) executes native provider/Create/
Join/leave/rejoin with three processes and real WebSocket APIs, but deliberately
does not populate frontend players. Neither is already an N-race harness.

Proposed progression:

* Create N isolated VM instances with their own guest threads, FS/TLS, FIFO and
  temporary storage, through an explicit audited relay profile. Bootstrap the
  machine/session/connection tables through native Create/Join from NET-4B,
  rather than writing N/ACK/participant arrays in the test.
* First exercise whole original barriers using their verified caller fragments
  on that genuinely established session. Record that caller **branches** and
  resource loaders are still outside this component test. A harness-only policy
  switch can reproduce retained waits before permitting the proposed guarded
  handoff; it must not manufacture pending bytes, callback responses or native
  timer values. Receiver progress is coordinated by actual events/contenders,
  with an external failing watchdog, not sleeps deciding success.
* For complete Start, use real frontend/resource initialization and original
  ready/player publication before invoking the whole ready/load chain. If that
  cannot be initialized without fabricated records, stop and report component
  coverage; do not claim readiness/car loading/countdown has passed.
* Check exact framed bytes from original sends at each hop, all original
  callbacks, peer-specific ACK publication/consumption, saved registers/ESP,
  frame ownership and cancellation. Reuse the heap/fixture boundaries only when
  declared; do not present a successful native barrier as a complete game frame.

For an all-active component path taking every bracketed startup call, B=2N+8.
These are **test expectations derived from code, not measured results**. Type4
counts exclude car/config/player sideband traffic and TCP/WebSocket overhead.

| N | Calls/returns per endpoint B | Returns across N endpoints | Original type4 callbacks across N endpoints | HOST type4 bytes per direction | Each CLIENT bytes per direction |
| ---: | ---: | ---: | ---: | ---: | ---: |
|2|12|24|24|72|72|
|3|14|42|56|168|84|
|4|16|64|96|288|96|
|8|24|192|336|1008|144|

Each invocation sends N-1 requests and N-1 replies:2(N-1) callbacks, with a
6-byte framed message for each. Unlike N=2, **total callback and function-return
counts are not equal for N>2**. HOST per-peer consumption is the success check;
void returns, skipped peers or cancellations must have separate outcomes.

| Test dimension | N=2 | N=3 | N=4 | N=8 | Required evidence / stop condition |
| --- | --- | --- | --- | --- | --- |
|Native lobby bootstrap|Retain accepted baseline|Accepted Safari lobby; reuse|Future transport + native join|Future transport + native join|Exact session/options/player identities, local indices and connection map; no fabricated participants. |
|Normal startup calls|Retain12-call regression|14 calls/endpoint|16 calls/endpoint|24 calls/endpoint|Original request/reply/ACK/consume for every eligible peer; type5 copy and actual resource branches verified separately. |
|Retained-wait causal test|Preserve existing proof|HOST peer1 and peer2 independently|Middle/last peer|Peer7 and out-of-order ACKs|Real bytes pending + receiver contender + depth1 before release, matching native callback/ACK and native return after guarded handoff. No source-peer mixup. |
|Order / repeated ID1|Both original ready calls|Client1/2 response orders|All selected permutations|Reverse/delayed peer order|No ACK is reused across call ordinals, no peer's ACK cell clears another's; do not add a wire epoch. |
|Negative admission|Existing controls|Repeat at N3|Repeat at N4|Bounds0/1/8/out-of-range|Wrong CALL/role/ID/ECX/frame/TLS/PC, no contender, depth0/2, already-satisfied ACK/request, cancel/no session, unmapped/stale connection all leave CPU/VM semantics unchanged. |
|Disconnect/rejoin lobby|Preserve NET-3A|Preserve accepted NET-4B|First/middle/last client|Every slot/reuse|Other streams/participants persist; identities follow native republish, no stale callback mutates a reused identity. |
|Loss during loading/barrier|Both ends|Both CLIENT positions|Middle/last|HOST and first/last peer|Original gates/live/cancel/timeout path, progress or native failure as designed. No forced ACK or deadline changes. Late join may be legitimately rejected after native Start closes joining. |
|Loss during running/control/results|Preserve validated paths and known limits|Each role separately|Representative peer positions|Each peer/control role|Input-credit path distinguished from type4; original cleanup and unaffected peers observed, no guarantee of rejoin during a native closed session. |
|First scene/countdown/world|Existing Safari evidence|Pending|Pending|Pending|Actual loaders complete, input rings/cursors progress and native world step/HUD clock advances; a menu or barrier return is insufficient. |
|Esc/Continue, early Quit, finish/summary|Retain NET-2/3 acceptance|Each peer initiator|HOST plus middle/last|HOST plus every peer|8,9/1,32,7,33 and original UI outcomes;34/35 or controls10/11 only when genuine branch evidence requires separate permission. |
|Graphics/CPU/VM/resources|Retain RGBA/ABI/FIFO suites|Repeat with candidate|Repeat|Repeat plus memory/load budget|Same image/state/resources/sync semantics; no physics/time/quality change. Node cannot validate actual GPU retirement or browser race performance. |

At N8 the HOST fans out over seven links and eight instances may impose large
asset/VM/GPU memory and CPU costs. Existing structural limits are not proof of
sufficient performance, nor grounds for enlarging buffers or reducing fidelity.
Native deadlines must remain real. A parent test watchdog only reports failure;
it cannot disable native timeouts or fake a successful lost-participant case.

### Criteria to authorize NET-4D

Authorize a **harness-first N compatibility experiment**, not a general Safari
race enablement, only with this explicit scope:

1. Verify unchanged two-machine production policy, original bytes and baseline.
2. Implement/test a separate transport capacity profile if N4/8 execution needs
   it; preserve existing default2/experimental3 and relay byte-only behavior.
3. Obtain native sessions and prove the exact HOST receiver/ACK dependency for
   N3, then every peer position and both pending PCs for N4/8, with the common
   caller-authenticated **harness-only** candidate and all negative controls.
4. Preserve the specialized Runtime8, role/action, cancellation, graphics-retire,
   FIFO, registers/stack and resource-lifetime contracts. No new callsites or
   fake native data are authorized merely by this report.
5. Report component versus complete caller/loading/input coverage and all native
   timeout/removal outcomes. Only after those gates pass propose the minimal
   production policy diff and a separate user-authorized Safari test. Do not
   declare N synchronization solved from this audit or a two-endpoint harness.

## Changes and preservation

Only `docs/net4c-n-player-race-sync-audit.md` is added. Ignored projections retain
original source-line/timestamp references and input hashes; raw Safari logs are
not copied to versioned paths. No additional instrumented build is needed for
this diagnosis. The104 protected historical artifacts, both NET-4B previews,
stable Glide2/Glide3 builds, pending NET-4A/4B/FIX changes, saved data and eight
unrelated files are preserved. No browser, relay restart, build, cleanup, commit
or push occurs in NET-4C.
