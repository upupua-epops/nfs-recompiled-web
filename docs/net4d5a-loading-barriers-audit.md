# NET-4D5A — Remaining native Loading barriers, N=2..8

## Decision and evidence boundary

**A grouped, callsite-authenticated Loading admission policy is justified for
NET-4D5B; adding an exception per identifier is unnecessary.** The remaining
type4 checkpoints use the same original barrier, source mapping, callbacks and
VM dependency. Indexed bounds and fixed-call arguments must remain distinct.
This is a proposal, not a new policy or a proof that admission alone completes
Loading. Resource transfers, configuration copying, input delivery and graphics
have additional contracts.

This task changes **no pre-existing file, production code or admission**.
Only new diagnostic harness/observer/test files and this report are added.
No Safari, preview, race, cleanup, commit or push is performed.

Reused reports: [NET-4C](net4c-n-player-race-sync-audit.md),
[NET-4D4A](net4d4a-loading-barriers-audit.md),
[NET-4D4B](net4d4b-loading-vm-admission.md), and the conditional-call analysis in
[NET-2G](net2g-synchronization-map.md). Historical acceptance statements in those
reports retain their original scope; the new Safari evidence is qualified below.

## Input identity: two documents, not three independent peers

All three supplied complete files were read. Common prefix:
`nfs3-net4d4b-loading-preview-20261113T223932Z-browser-log-`.

| Suffix | Lines / bytes | Native identity | SHA-256 |
| --- | --- | --- | --- |
| `2.txt` | 846 / 910888 | CLIENT1: HOST flag0, local machine1, count3 | `fb0eae665101e9b0adfcbdde2ae9e30c564d7767138adfb960281d04a2735685` |
| `3.txt` | 851 / 1018751 | Same CLIENT1 document, later export | `1f7daac64cc6b1b13040776e77f88c75406dcd3bf90b259dac12b3805a61cd9f` |
| `4.txt` | 864 / 1113633 | HOST: HOST flag1, local machine0, count3 | `2eccdf7bbd3c88703f4b2a00c8894a68a738634cee828f09ff500fb65b8711e1` |

**Every byte of `2.txt` is the prefix of `3.txt`**: the latter appends five lines.
Both contain the same main host-thread7524368, original entry`4f7fa0`, native
machine1, stream4, event history and final native sample time. They must not be
counted as two CLIENTS or independent repeated success. No direct CLIENT2 log
is supplied; no direct CLIENT2 final PC, queue or native return is claimed.

HOST does independently witness original responses from native peers1 **and2**
for15/16, via callback source→machine mapping and per-peer ACK publication and
consumption. That is strong indirect evidence for peer2's response path, not a
substitute for its own full log or proof of its later state.

### What Safari establishes

The new `net4d4b.phases` counters show, for both15 and16:

* HOST: one call, native return and scope exit; published/consumed arrays
  `[0,1,1,0,0,0,0,0]`.
* CLIENT1: one call, callback, request publication/consumption, reply, native
  return and scope exit. The duplicated export does not add another occurrence.
* Readiness remains complete. Original timeout/inactive-peer/cancel exits and
  diagnostic drops are0. HOST has8 total original ACK consumptions: two readiness
  invocations plus15/16, each from two peers.

At the next wait, HOST and CLIENT1 have these independently captured states:

| Endpoint | Latest native PC / expected ID | VM owner / depth / contenders | Native clock / deadline | Recorded hold |
| --- | --- | --- | --- | --- |
| HOST | `4a6ab0` /17 | Main7520248 /1 /2 | 7491 /15171 | 32492.24ms |
| CLIENT1 | `4a6b87` /17 | Main7524368 /1 /2 | 6822 /14502 | 24757.54ms |

The caller is `49bb07` on HOST and `49bb83` on CLIENT, within `49bab0` at source
index2. A CALL site is not the spinning PC. The clocks remain fixed across
post-stall observations; 60<<7 adds7680 native128Hz ticks to each deadline.
Independent VM hold/wait times are not summed as exclusive time.

HOST stream65541 ↔ CLIENT1 stream4 is identified by **both directional totals
and hashes**: HOST TX/CLIENT RX1613, hash3493865497; CLIENT TX/HOST RX416,
hash4085962507. HOST consumed all416 bytes; CLIENT1 consumed1607, leaving6.
The HOST second link has TX1207/RX318, without a second CLIENT log to correlate.

The first blocked dependency has moved: HOST now has **no queued ACK17**, while
CLIENT1 has six unread bytes after answering16. Native control flow identifies
the next broadcast as request17; the CLIENT's type4 dispatch count stays4
(readiness twice,15,16), and it has no request17 publication. No raw Safari
queue dump is present, so identification is not based on length6 alone. The
new component harness additionally captures the actual framed request17 and
matches sender/receiver hashes without altering padding.

HOST receiver `4df730` is recorded at transport stage3, wakes1334/readmissions1333.
CLIENT1's last transport marker is **stage4**,887/887: it is historical and does
not pinpoint its present acquisition wait. Its main VM ownership, unread data,
stopped receive progress and two contenders constrain the failure; the exact
CLIENT receiver's current mutex instruction is not captured. The Node
reproduction supplies the controlled transport/callback evidence.

Old `net2i.calls=4, scopeExits=4` does **not** mean17 returned: the D4B source
scope rejects index2 before counting it. The passive D5A observer covers17 and
later IDs explicitly in the harness; it confers no new admission.

### Later transport closures: retain, do not reverse causality

HOST `4.txt:849`,23:03:16.235 UTC: relay event13 for stream65541, error10054.
At line859,23:03:17.692: the same event for65542. This is a real secondary
connection-reset indication, not an all-zero-error session. The final cached
transport object includes the first reset but predates the second; native
barrier clocks/cancel state remain stalled.

Both resets occur after the barrier17 stall was already established near
23:02:44.96. The cause of the closures is not established; do not attribute them
to a user tab close, relay defect or native timeout without evidence. The harness
reproduces the original stall without resets, so they are not necessary to its
first cause. They make disconnect/cancel progress a required future test.

## Original binary audit and complete initial-load map

Pinned Modern PE:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Independent checks in this task match **4127 instruction records in45 functions**,
all26 direct CALL encodings/displacements to`4a6a10`, and the19-entry original
callback table at`55ecbc`. No mismatch is ignored. Generation verifies51079
instruction records and selects940 whole functions/registers945 entries for the
isolated dependency fixture.

Source anchors below refer to
`build/modern-glide3-game-generation-1080-v1/nfs3hp.*.cpp`.

| Order / IDs | Original function / exact CALL(s) | EAX / EDX / context | Work and dependency |
| --- | --- | --- | --- |
| Completed readiness1 twice | `49abd0`, `.25.cpp:6129`; `49acb1`, `49acc0` | 60,1 then30,1; native ready/membership checks | NET-4D3, unchanged. Same ID, distinct native invocations. |
| Source15+i, i=0..N−1 | `49bab0`, `.25.cpp:10640`; HOST`49bb07`, CLIENT`49bb83` | 60,15+ECX; ECX is source owner i | D4B covers only i0/1. Remaining17..14+N require the same VM handoff for every eligible peer, not just owner i. |
| Redistribution23+i, i=0..N−1 | Same function; HOST`49bc3b`, CLIENT`49bc5c` | 60,23+ECX | Original HOST car redistribution and per-owner checkpoint. Existing scopes still restrict N/index to2. |
| Resource completion31 | `49acd0`, `.25.cpp:6493`; `49acea` | 30,31, after whole`49bab0` | Followed by original session-player/car→race-configuration conversion and ready reset. Not performed by the isolated CALL fragment. |
| Optional scene13 | `474ca0`, `.21.cpp:4606`; `474cae` | 60,13 | `4a3690:4a36f3` takes it when`[6fd3a0]!=2` and`[55d000]!=1`. Barrier precedes scene/resource setup. |
| Optional configuration3→4 | `4c5e80`, `.30.cpp:31794`; `4c5f05`, `4c5f9e` | 90,3 then30,4 | `4a33f0→477f60:477fba`; original error test`4a33d0()==0`, mode`[6fd3b0]` neither0 nor1,`[6fd3a0]==0`. Native tag5 byte transfer occurs between them. |
| Optional network-input5→6 | `4c63f0`, `.30.cpp:33498`; `4c6429`, `4c64c8` | 90,5 then60,6 | `4a3690:4a37de` when native world-entry flag`7d3698` is set; network ring branch requires`[6fd3a0]<=1`. Original critical-section and input initialization precede/use it. |
| Entry into world/countdown | `4a3690:4a37e3→4c4e40`, `.30.cpp:27286` | Native input/ring/credit decisions, not another identified Loading type4 CALL | Real controls/type6 delivery and world step`4c48d0` must progress. Returning6 alone does not establish this. |

With all optional setup branches taken:

```text
1 → 1 → (15+i, i=0..N−1) → (23+i, i=0..N−1)
  → 31 → [13] → [3 → 4] → [5 → 6]
  → original input buffering / world loop / countdown / racing
```

There are **12 distinct initial-load CALL PCs across both role branches**,
including the two already handled readiness sites. The post-readiness group
contains10. Dynamic invocation count is2N+8 per endpoint on this fully guarded
path; after the four completed D3/D4B invocations, at most2N+4 remain:

| N | Remaining source IDs | Redistribution IDs | Fixed/conditional remaining | Maximum remaining invocations |
| --- | --- | --- | --- | ---: |
| 2 | none |23–24|31,[13],[3,4],[5,6]|8|
| 3 |17|23–25|same|10|
| 4 |17–18|23–26|same|12|
| 8 |17–22|23–30|same|20|

This is a conditional path count, not a claim that every mode takes every pair.
Cancellation, load errors, replay/other modes or no world-entry request can
redirect execution. Runtime8, Continue9/1, Quit32, teardown7, summary33 and
results34/35 are **outside** initial Loading; do not authorize them by ID range.

### One type4 contract; several different surrounding contracts

Every tabled checkpoint uses original `4a6a10`, `.27.cpp:12980`:
HOST broadcasts through`4a60e0`, then waits m=1..N−1; CLIENT waits for one request.
`4a6440→4a6c40` dispatches the real type4 payload. HOST`4a6650` resolves the
source connection,`4a6c84` publishes that peer's ACK and`4a6b60/67` consumes it.
CLIENT`4a6cc7` publishes the request,`4a6c12` clears it and`4a6c33` replies.
Native return`4a6c38` is void, not a Boolean success. Native no-session/cancel,
removed-peer and deadline exits must remain distinguishable from matching ACKs.

The two pending PCs are always`4a6ab0`/`4a6b87`. Native`4e7630(0)` pumps scheduled
callbacks but does not release this process's VM. The receiver and native timer
need it; FIFO cannot help until ownership is released. The original native
clock is128Hz here, not the64Hz world/HUD clock. Do not alter either.

Separate dependencies must not be renamed as more barriers:

* Car-source data: tags15/16, handlers`49b3e0/49b500`; HOST redistribution:
  tags17/18, handlers`49b470/49b520`. `49b800/49b9b0` send native metadata/chunks;
  `49b540/49b5f0` allocate/open/accumulate the actual car resource. Barrier17 is
  **type4 with identifier17**, not metadata message type17. Actual car predicates,
  completion, file errors and original textures/models remain independent.
* Configuration: whole`4c5e80` sends2192 bytes from`6fd39c`, in11 tag5 chunks
  of208 bytes maximum, before request4. Callback`4c6080`, `.30.cpp:32366`, copies
  data and advances`7d36d0`; CLIENT restores local selected-car fields afterward.
  Requiring cursor2192 *before granting admission* at4 would deadlock the very
  callbacks needed to receive those bytes. Validate copying as an outcome.
* Input: original`4c62a0:4c6394→4c63c0` creates critical sections through
  `4c7b30` and`4c5520`, then runs`4c6a40`. `4c63f0` uses`4c7b50`, initializes
  eight128-slot rings, pre-fills four slots, sets credit`560104=3`, resets native
  cursor state and runs6. These are genuine native writes, not harness values.
* After6: `48f550→48fa10→4c60c0` produces actual type6 controls. HOST
  `4c61e0→4a6650→4c66a0` and CLIENT`4c6530` route them;`4c6870` gathers controls,
  `4c67a0` consumes slots and`4c6ae0` applies native producer/credit bounds.
  `4c4e40` conditionally calls actual world step`4c48d0`. Racing-player count
  `6fd514` and slot mapping are not simply machine count N. None is a type4
  barrier or permission to fabricate controls, change credit or pace the world.

## Diagnostic N-VM results with all admissions unchanged

New files: `experiments/net4d5a/{CMakeLists.txt,observer.h}`,
`scripts/{prepare-net4d5a-fixture.py,run-net4d5a-loading.cjs}`,
`tests/{net4d5a_loading.cpp,test_net4d5a_audit.py}` and this report.
The observer only reads native state and increments bounded C++ counters for
IDs0..35/per-peer cells; it delegates all existing decisions to D4B unchanged.
No per-loop/draw logging or new handoff rule is introduced.

Each scenario starts independent HOST+CLIENT VMs, real resource/catalog/menu
bootstrap, original Create/Join and Ready/Start. Endpoints/EA data are not
constructed by the controller. Resources are read-only host inputs copied to
private MEMFS, never real user saves or IndexedDB. The N relay is the existing
owned ephemeral test adapter, not the live browser relay8004.

**These are independent components, not one successful Loading run.**
`source` uses the existing D4A source-loop component. `redistribute` executes the
original frame plus complete native second role/owner loop and original epilogue.
`done`/`scene` execute only byte-verified original argument-setup/CALL fragments
at31/13. `config` executes whole`4c5e80`. `input` executes original`4c63c0` then
whole`4c63f0`. Existing stable scopes are attached at their actual original CALLs;
no admission implementation or allowable decision is expanded. Optional outer
scene/config/world branches are not executed/proved true by invoking a component.
The caller fragments are not registered replacements for original functions.

First order: HOST starts; idle CLIENTS wait for their **actual original callback**
before entering the component. This creates no request/ACK. Second order starts
all VMs together. Stopping an owned blocked test process is not counted as a
native return/cancel or as game progress.

| Component | N2 | N3, N4 and N8, callback-before-CLIENT-entry order |
| --- | --- | --- |
| Source |15/16 return naturally|HOST17 / all CLIENTS17; original requests queued6 bytes each, callback17 not run|
| Redistribution |23/24 return naturally|HOST23; CLIENTS answer23 then wait24; replies23 queued6 bytes per HOST link|
| Completion fragment |31 returns|HOST31; CLIENT fragments answer/return31; replies queued at HOST|
| Scene CALL fragment |13 returns|HOST13; CLIENT fragments answer/return13; replies queued at HOST|
| Whole configuration |3/4 return|HOST3; CLIENTS answer3 then wait4; no HOST tag5 transfer yet|
| Native input initialization |5/6 return|HOST5; CLIENTS answer5 then wait6|

**All24 final scenarios pass their diagnostic assertions.** This means the
stated native returns or specific stalls were observed, not that24 Loading runs
succeeded. N>2 waits have held VM depth1, real contenders, absent HOST callbacks
for the pending phase and no native timeout/inactive/cancel completion. Framed
request bytes, SHA-256 and per-stream sender/receiver mapping are checked.
Native CLIENT replies are checked where they can execute.

Six additional N3 simultaneous-entry controls pass. Redistribution blocks
HOST23/CLIENT23; completion31/31; scene13/13; configuration3/3; input5/5. Source
still completes15/16 and blocks17/17. These demonstrate CLIENT-side starvation
when a request arrives after entry, and HOST-side starvation after replies arrive.
A common policy must handle both orderings without requiring publication before
admission. They do not grant any new release.

For N2 configuration, the real callbacks process11 chunks/2192 bytes and cursor
2192. HOST/CLIENT configuration hashes before local restoration match274299764.
This is count/cursor/hash evidence, not a claimed byte-for-byte captured buffer
comparison. N2 input initialization reaches native credit3 and clears input
setup flag560108 after6. Neither test validates ongoing type6 traffic or motion.

### Retained harness dependency failure and full-function limit

The initial input unit setup invoked only`4c5520`, omitting its companion
critical-section initialization. Both N2 VMs reached5 then faulted in
`4c7b50→EnterCriticalSection`, reading uninitialized`560114`. This was a **harness
precondition failure**, not evidence of a browser/runtime defect. The PE identifies
its writer`4c7b30:4c7b41` and original parent`4c63c0`; the corrected test invokes
that whole original initializer. No pointer, CS object, native success return or
input flag is manufactured. The failed ignored trial is retained, not counted
as a pass. The final24-case matrix uses fixture/harness v2.

A fresh whole`49bab0` attempt in N3 still aborts at the explicit harness UI
boundary`444be0` before the resource loops. The original15 Loading UI pumps and
scene/driver dependencies have not been supplied. No success stub is substituted.
The completed component matrix therefore cannot demonstrate contiguous resource
loading→31 conversion→scene/config→input→first world update. Higher source
indices18..22, redistribution25..30, HOST4/6 and bulk-resource cases remain
static/partial coverage until a future candidate can reach them naturally.

## Proposed grouped NET-4D5B implementation — no code implemented here

Use a **Loading-only callsite table and one safe handoff mechanism**, composed
with existing D3/D4B/stable admissions. Effective post-readiness scope is exactly:

| Group | Exact callsites | Required argument relation |
| --- | --- | --- |
| Source |HOST`49bb07`, CLIENT`49bb83`|EAX60; EDX=15+i; original saved ECX=i,0≤i<N≤8|
| Redistribution |HOST`49bc3b`, CLIENT`49bc5c`|EAX60; EDX=23+i; same source-index contract|
| Completion |`49acea`|EAX30,EDX31; fixed call, ECX is not a machine bound|
| Scene |`474cae`|EAX60,EDX13; original conditional scene branch|
| Configuration |`4c5f05`,`4c5f9e`|EAX90/30,EDX3/4; native configuration function/branch|
| Input initialization |`4c6429`,`4c64c8`|EAX90/60,EDX5/6; native network input branch|

For15/16 retain the accepted D4B behavior/diagnostics and two-machine delegation;
for readiness retain D3 unchanged. Extend only the indexed source bound and the
eight additional post-readiness sites, not runtime/control/results. A dispatcher
can share checked guard/retirement helpers; do not duplicate mutex scheduling or
relax the stable rule table globally.

### Required common guards and limited specialization

* Explicit host-side caller scope from the translated original CALL, same
  application/CPU/host thread/FS, native frame and argument tuple. No fabricated
  return PC. Invalid/nested contexts mask their parents; no receiver callback
  gains admission by merely matching an ID or pending PC.
* Indexed scopes alone check source index against captured/current native N
  and `[EBP+12]`; fixed scopes must not treat arbitrary saved ECX as that index.
  `[EBP-4]` must match the exact expected phase in all cases. An ID-range-only
  predicate is insufficient, including for repeated readiness/runtime ID1.
* Real TCP2/Client-Server1/established session3, bounded unchanged membership,
  genuine local role/mapping, no cancellation/termination. HOST peer m is actual
  ESI1..N−1, independently of source i. Validate original aligned/bounded distinct
  records/table mapping and the matching pending ACK/gate/live condition. CLIENT
  uses its real HOST record and pending request. Respect native consumed words
  and eligibility; never require an extra global aggregate ACK.
* Actual bound main VM owner (`4f7fa0` browser,600000 only in harness), depth1,
  actual contenders, no reentry. Reuse audited graphics retirement, controlled
  release and FIFO readmission. Preserve architecture/stack and legitimate
  cancellation changes without restoring over them; add no sleeps or pacing.
* Native stage-specific prerequisites matter: scene/error/mode branches for13
  and3/4, valid original initialization for5/6. Do not call state-mutating native
  initialization from inside an admission guard. Capture/check context and
  independently prove those setup functions in the harness.

**One common mechanism is supported for these type4 waits under a stable Loading
roster; no per-ID exception is evidenced.** This is not a universal policy for
all waits/all session changes. D3/D4B's frozen identity/all-live-record assumptions
need deliberate disconnect/removal tests: native gates can skip a removed peer,
whereas refusing every handoff on any roster change can strand another eligible
peer and the native timer. Do not silently weaken that guard or synthesize an ACK;
validate original cancellation/eligibility/liveness before promotion. The late
Safari resets make this a concrete acceptance risk, not a proposed transport fix.

### Minimum grouped acceptance plan

1. **Harness-only candidate first**, without changing existing policies: N2/3/4/8,
   both arrival orders, all source i0..N−1 and redistribution i0..N−1, then31,
   conditional13, whole native3/4 and whole5/6 after real initialization.
   Every expected peer: original callback→publication→consume→return exactly once;
   no timeout/cancel/inactive exit disguised as success. Observe callbacks in
   flight and out-of-order peer ACK arrival without imposing a new protocol.
2. Verify configuration copy independently: original2192 bytes before CLIENT
   local restoration, callback chunks/cursor and full bounded byte comparison;
   ordinary/native car predicates and conditional resource transfer completion.
   Do not require payload completion as a condition for admitting its consumer.
3. Negative controls: unlisted CALL, wrong role/timeout/phase/index, i≥N/negative
   encoding, confused i/m, unknown/duplicate connection, satisfied ACK/request,
   gates/closure/cancel, changed membership, wrong CPU/FS/application/thread,
   nested scope, recursive depth, absent contenders and handoff reentry. Check
   no new permission at runtime8, Continue1/9, Quit32,7,33,34/35 or an unrelated
   use of either pending PC. Verify two-player delegation and byte-identical CPU
   architecture/stack at live handoffs.
4. Do not bypass the known graphical boundary: either supply genuine existing
   graphical/frontend initialization in a separately authorized integration,
   or explicitly stop contiguous Node coverage there. Prove original31 player/car
   conversion and correct slot/racing-player counts before interpreting type6
   tests. First input/world/countdown progress is a separate acceptance gate.
5. Only then consider a separate MEMFS Safari preview and fresh three-endpoint
   logs with **three distinct native identities**. No such preview is created now.
   N4/8 Node evidence is not browser relay capacity8 or browser race validation.

The next grouped change can therefore remove the demonstrated admission family
limitation without repeatedly guessing the next numeric ID. It cannot promise
complete Loading/racing or solve resource, scene or input dependencies by itself.

## Reproduction, tests and preservation

Final diagnostic artifacts:
`build/net4d5a-fixture-v2`, `build/net4d5a-harness-v2`,
`local/net4d5a-review-v1/{matrix,arrival-controls,matrix-summary,native-audit,calls-callbacks,summary}.json`.
Input logs/packet histories remain ignored and are not published.

```sh
source ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
export PYTHONDONTWRITEBYTECODE=1
local/modern-tools-py313/bin/python scripts/prepare-net4d5a-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net4d5a-fixture-NEW
emcmake cmake -S experiments/net4d5a -B build/net4d5a-harness-NEW -G Ninja \
  -DNET4D5A_CORE="$PWD/build/web-net4d4b-v1/libnfs_core.a" \
  -DNET4D5A_FIXTURE="$PWD/build/net4d5a-fixture-NEW"
cmake --build build/net4d5a-harness-NEW -j 2
# One example; use fresh output paths for each N/scenario/order.
node scripts/run-net4d5a-loading.cjs \
  build/net4d5a-harness-NEW/net4d5a_loading.js build/net4d5a-fixture-NEW \
  local/web-data-glide3-five-fog-v1 local/net4d5a-source-N3-NEW \
  3 C 1 source request-first
```

Scenarios: `source`, `redistribute`, `done`, `scene`, `config`, `input`; alternative
order `simultaneous`. `whole` intentionally tests the explicit unavailable UI.
C enables the **existing** D3/D4B profile, not a D5B candidate. Four new Python
checks pass: original PE/CALL/table verification, complete pre-existing-source
integrity, literal duplicate-log detection and all24 scenarios plus real framed
packet correlation. Compile/link passes with warnings-as-errors and the existing
SDK pthread/memory-growth advisory. No production build or GPU test is needed
or claimed: production and graphical code are unchanged.

All891 pre-existing nonignored files retain their hashes, including every
admission header/adapter. The114 protected artifacts, prior D3/D4B previews,
builds, guard data and eight foreign files remain intact. No cleanup, database
access, preview, Safari test, commit or push.
