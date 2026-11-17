# NET-4E12P — Passive pre-Runtime8 diagnostics

## Result and scope

Added bounded passive witnesses for the unresolved failure described in
[O](net4e12o-host-esc-regression-audit.md) and
[E11](net4e11-post-continue-freeze-audit.md), on top of the unchanged
[N](net4e12n-host11-host10-n3-fix.md) admission policies.

The final build, source/ABI checks, native components N2/3/4/8, protocol
comparisons, CPU regressions and seven technical Safari GPU probes pass.
A separate experimental preview is available:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e12p-pre-runtime8-preview-20261116T175844Z/nfs3hp.html>

Automatic Create/Join roles; relay `ws://127.0.0.1:8004/net1`; temporary MEMFS.
No IndexedDB mount, real settings/saves, main URL or old preview is changed.

**This is diagnostic instrumentation, not a fix or a demonstrated cause.**
No game/race/menu session was automated in Safari. Only the authorized technical
GPU probes used Safari. Runtime DLL binding/game startup in this new preview
remains a manual check; the native DLL package and identities were verified.
No new VM admission, native state, message, EA callback, ACK, input, timer, retry,
sleep or pacing opportunity is introduced.

## Activation and collection

`NFS_NET4E12P_PASSIVE` is OFF by default and requires the unchanged N profile.
The experimental game installs passive hooks for its one application instance
before guest execution. Other applications and probes leave the hooks null.
Hooks are removed when the diagnostic session object retires.

The two relevant native CS objects are watched from their original use, so an
owner acquired before Esc is not lost. Detailed thread/VM capture arms on the
original world entry, an observed Esc or native coordination. Remote CLIENTS
therefore need no synthetic keypress. Until arming, VM hooks are null; after
arming, VM metadata publication is limited to actual contention or a monitored
CS acquisition in flight. Idle, uncontended VM loops do not publish cells or
read a diagnostic clock through that path.

Snapshots appear as **`net2i-barriers.net4e12p`**, including the final downloaded
summary. Existing N/E2B/E4/E6/E8 traces, original barrier/ACK counts, graphical
and race-clock observers, and `net2b-transition.transport` remain intact.
The preview adds no per-frame/draw console output. It retains current state
independently of the older event rings' retention limits.

## Instrumented locations

### Original critical sections and VM

The Win32 Enter/Leave/Delete implementations call an optional observer around
**the existing operations**, retaining their order and arguments. For Enter:

1. Before original VM release.
2. After that release, before the original CS lock.
3. Original CS lock returned.
4. Before original FIFO VM readmission.
5. Original VM readmission returned.

For Leave: stage6 is release intent; stage7 follows the original CS unlock;
stage9 precedes the original VM readmission after its original release; stage10
follows readmission. Stage8 records native deletion before the existing free.
No diagnostic call releases/acquires VM or changes a lock operation.

Only objects resolved from the original native slots **`7d36d8`** (input) and
**`564480`** (TCP) are classified. Storage pointer equality is established while
the original ABI already owns VM. Their opaque C++ object identity, native CS
storage address and observer generation are retained. Deletion invalidates a
matching observed object, even if its native slot has already changed.
Unrecognized objects are not labeled as either CS.

`Mutex::lock/unlock` publishes observed owner, guest entry, recursive depth and
VM ticket-contender count **while its original mutex is already held**. It does
not acquire a diagnostic mutex. This records real recursion and ownership;
it does not infer them from a function entry. Attempt/readmission-stage counts
are separate from observed outer owner transitions.

Explicit `CsSite` scopes identify the original imports inside the five audited
functions `4c55a0`, `4c60c0`, `4c61e0`, `4f6640`, `4f7030`, including
`4c564a/4c5679`, `4c624b/4c6267`, `4f6665` and `4f709a`.
These scopes wrap the literal original CALL, without reading an x86 return
address. A CS used elsewhere may have caller PC0: that means **unknown caller**,
not an invented callsite. Object/ownership observations still apply.

### Native send, receive, callback and world

Read-only entry/exit scopes cover:

| Lane | Native scope / selected checkpoints | Question answered |
|---|---|---|
|0 world|`4c48d0`, `4c55a0`, `4c4d80`, `4c4be0`; action-test boundaries `4c4e1b/4c4e20`|Last world/coordination/pause/menu function entered or returned|
|1 sendSite|Original `4c566d` CALL, entry/return|Was the pre-Runtime8 broadcast attempted/returned, with which original header/target?|
|2 sendEntry|`4a60e0`|Outer native send/broadcast progress|
|3 providerSend|`4f7030`; `4f70d6/4f70db`|Selected real TCP framed-send path, underlying send call/return and raw result|
|4 callback|`4c61e0`, `4c60c0`; original dispatch `4a645e`|Input callback/aggregation progress and original dispatch kind/peer registers|
|5 criticalSection|Enter/Leave stages above|Which original lock or VM-readmission operation remains in flight?|
|6 barrier|Whole `4a6a10` entry/exit|Did native execution reach a barrier? Actual success still comes from original ACK/return witnesses|
|7 receive|`4f6640`; `4f6746/4f6749`, `4f6769/4f676e`|Original callback invocation/return and subsequent native recv/consume call/return|
|8 nativeSample|Already-owning world/barrier boundaries and original timer entry `48ed30`|Fresh coherent native state and clock even when world progress stops|
|9 priorObserver|Before/after existing N checkpoint calls|Did execution stop inside the prior observer, rather than deeper native send/callback code?|

Scopes use const CPU observations and do not change registers, flags, stack,
termination or native returns. Stage1 means entered; stage2 means the original
function returned; stage3 means termination was observed at scope retirement.
A returned scope is **not automatically a successful protocol transition**.
The old exact barrier/ACK counters retain that contract.

The `4c566d` original caller has just written a live12-byte stack buffer.
It is copied only when the observed EDX equals EBP−12 and EBX equals12.
For lane1/PC`4c566d`/stage1, verify those conditions from data7/12/8: data9–11
then contain the actual three original dwords, including native padding and
target. If the condition fails, those fields use the ordinary register layout
and **no header is available**. No range-map lock, unsafe guessed packet read,
TCP peek, queue consumption or retained guest pointer is added.

Other message kinds are identified by original function/dispatch registers,
not by guessed queued bytes. Actual stream IDs, received/queued/consumed bytes,
readiness and recv counters remain in the existing passive transport snapshot.

### Esc and coherent native samples

Existing browser/SDL/Win32 diagnostic stages10–15 now pass Esc down/up to the
optional observer regardless of pause reason. The old pause-only observer and
actual input delivery are unchanged. Only key27 and messages256/257 are retained.
Each observed host thread keeps first/last events and counts per stage; this
supports a single fresh-session Esc without logging every key/frame.

The first native coordination trigger is retained independently. It is a
nonzero EAX or native pending-coordination observation at `4c55a0`, **not proof
of a particular physical key**. DirectInput's internal buffer consumption is
not separately traced; original action-test boundaries and the native trigger
provide the additional native evidence. Missing a keyboard stage does not
by itself prove dropped input.

The original timer callback entry, while it already owns VM, copies only pinned
native fields: clock`79c1a4`, race ticks`7d3684`, pause`7d36a0`, input-disabled
`560108`, coordination`7d36c0/c8/cc`, consumed/produced input`7d5714/18`, cancel,
request, GO flag and local/count identity. No new timer or extra VM acquisition
is used. Values are sampled before that callback's original body advances them.

`machine/machines/hostRole` are observed native values; `epoch` is the existing
audited Start observer epoch, not an invented EA membership generation.
Native state remains unknown until a valid sampling boundary executes.

## Snapshot interpretation and limits

The JSON describes its `cellFields`, `objectFields`, `nativeSampleFields`,
`keyFields`, lane and stage meanings. Each cell contains a local monotonic
microsecond timestamp and a per-instance sequence. Cross-browser sequences and
submillisecond times are not globally ordered; correlate native machines,
message/phase/cursor and per-stream transport evidence.

- Fixed capacity:12 host-thread slots,10 current lanes each, first/last key
  cells per stage, two CS objects, one VM object and one first-trigger cell.
  Raw SDL thread ID0 is supported using an internal ID+1 claim key; the output
  decodes the original ID. Browser thread0 is distinct from VM-owner0/unowned.
- Cells have atomic fields and version publication. A reader makes one attempt:
  `coherent:false`/empty data means **unavailable**, without waiting or retries.
  No non-atomic data is read concurrently. Required atomics/pointers are checked
  at compile time to be lock-free on the target.
- There is no globally atomic owner graph. Compare the individual sample times
  and observer generations; a stable multi-second graph is stronger than a
  transient mixed snapshot. Slot exhaustion is explicit in `slotOverflow`.
- Object mirrors are published before the original SDL unlock. Owner0 can
  precede that actual unlock briefly: require release-completion stages when
  interpreting such a state. A stuck release intent must not be called free.
- CS hold times begin at the acquisition observation. VM hold intervals are
  lower-bound observations and restart after a coverage gap. Inspect
  `coverageActiveApprox`, timestamp and `vmCoverage`; an old cached VM owner is
  not automatically live. Existing `pause-admission` owner evidence remains.
- Generations are observer object-lifetime generations. A new native session
  is not synthesized, and this page's first trigger is not reset by Create Game.
  This preview is intended for **one fresh session**. First/last records are
  not an unlimited transition history.
- The map mutex itself is not instrumented. A pending lane9 prior-observer
  call can localize a stop inside that observer, but its map-lock owner would
  still require separate evidence. Other unrecognized locks remain unknown.

Writers perform bounded atomic publication and monotonic clock reads only;
no allocation, string formatting, console output, mutex/try-lock, native call,
wait, sleep, retry or scheduling operation is added in those writers.
Only the independent snapshot reader formats bounded JSON. Download never
acquires guest VM or either native CS to obtain these witnesses.

## Validation and retained evidence

Final source profile: `build/net4e12p-passive-profile-v9`.
Private complete evidence: `local/net4e12p-review-v1/`.

| Test | Final result / exact coverage |
|---|---|
| Game and component C++/WASM builds | PASS; same native instruction bodies; SDK memory-growth/large-package warnings retained |
| Source/provenance tests |5 PASS; remove passive insertions to recover original N translations and pre-P core operation bodies; every admission/predicate source hash unchanged |
| Passive publication unit |20000 concurrent publications; coherent reads checked for mixed-field errors, incomplete reads explicitly unavailable; keys, metadata, contention coverage and hook removal tested |
| N and inherited guards |5719 +34898 checks PASS; no widened HOST11/HOST10 or other admission |
| Final N2/3/4/8 native components |24/24 PASS; source/redistribute/done/scene/config/input; original callbacks, ACKs, completed links, return values and phase counters equal N |
| HOST11/HOST10 direct components |8/8 expected outcomes over two phases, old/new policy and both response orders; real original replies/publications/consumptions exactly once; framed bytes including padding and per-endpoint order equal N |
| CPU/WASM regressions |7/7 PASS: FIFO/VM, pause input, Glide3 threads, guest networking, roles, lobby, config |
| Other applicable groups |13/13 PASS: source/resource/runner, Ready contracts, download, temporary/persistent launchers, preference storage and previous guard programs |
| Safari technical GPU |7/7 exit0; emitted RGBA samples equal N; four complete1228800-byte full/sampled-diagnostic A/B comparisons identical within the probe; exact final game core archive matched |
| NET-4E15 transport |PASS for its supported three-endpoint transport scenario; not a racing-world reproduction |
| World scenarios |`early_race_results` /`client_leaves_race`: NOT_REPRODUCIBLE, exit3; not passes, and not a substitute for Esc/world execution |
| Package / HTTP |Five artifacts and manifest hashes verified; all three native driver resources verified, including `drivers/nglide/voodoo2a.dll`; MEMFS, roles, relay8004 and isolation headers verified |

The harness uses the existing original frontend, transport, callbacks and
barriers. Diagnostic arming is explicitly enabled as a test configuration;
it does **not** inject an Esc or reproduce the world. Real TCP-CS metadata and
fresh original timer samples are observed. The four original old-policy blocked
HOST10/11 components also positively verify the VM witness: actual main owner,
entry`600000`, depth1 and real queued contenders, independently of a CS wait.
This is a controlled original barrier block, not the Safari Esc failure. The input/world CS can remain
unavailable in these components; its real paused-world owner graph and the
Esc/menu path still require Safari. No full-world execution or actual freeze
reproduction is claimed. N2 component and CPU pause regressions pass; this is
not a new manual N2 racing/pausing acceptance.

The GPU full-image A/B checks compare the probe's full/sampled timing modes;
the comparison against retained N uses emitted RGBA witnesses. They are not
pixel dumps of a multiplayer race or a Windows parity claim. Renderer, shader,
Fog levels, physics, clocks and FIFO implementation bodies are unchanged.

### Observer cost

Eight interleaved rounds of20000 original uncontended `Mutex` lock/unlock pairs
measured recording off/on in Node/WASM. Median off2.582ms, on5.658ms:
**about0.154 microseconds extra per recorded pair**. All80000 recorded outer
acquisitions/releases are accounted for. This includes metadata publication
for a watched ordinary mutex, not all CS boundary hooks or contended VM cost.
It also does not compare the new dormant hook branch with an old core build.

The relative cost is large for this deliberately tiny mutex-only operation;
the absolute cost and restricted capture motivate the design, but do **not**
prove a negligible racing overhead. Any concurrent instrumentation may change
an interleaving or the probability of reproducing a race. No speed or FPS claim
is made. Raw rounds and all outcomes are retained.

Two development compile errors (an unused diagnostic argument, then a JSON
serialization syntax error) were fixed before the final validation; their
failed logs remain. Earlier successful development runs are also retained.
No final network/Ready failure or unexplained regression was replaced by a
rerun. The historical Ready intermittence remains a separate known incidence.

## Files changed

New:

- `include/lib/nativewaitaudit.h`: optional null-by-default observation hooks.
- `experiments/net4e12p/{state.h,observe.h,CMakeLists.txt}`: fixed atomic cells,
  explicit native scopes, sampling/export and component test build.
- `scripts/prepare-net4e12p-{profile,components}.py`,
  `scripts/run-net4e12p-loading.cjs`: pinned diagnostic profile and reuse of the
  original component runner without changing its protocol or success criteria.
- `tests/net4e12p_{loading,guards,baseline_guards,diagnostics,overhead}.cpp`,
  `tests/test_net4e12p_profile.py`: instrumentation, compatibility and cost tests.
- This report.

Preexisting files edited only for diagnostic integration:

- `src/lib/{mutex.cpp,winapp.cpp,pauseaudit.cpp}` and
  `src/lib/winapi/kernel32.cpp`: witnesses at existing metadata, timer/key and
  CS boundaries; original native/synchronization operations preserved.
- `experiments/net1/guest.cpp`: opt-in combined snapshot export only.
- `experiments/modern-glide3/game_preview.{cpp,html}`: session installation and
  passive Esc-stage eligibility; original input handling unchanged.
- `CMakeLists.txt`, `cmake/Web.cmake`,
  `scripts/stage-glide3-game-preview.py`: opt-in, notice and provenance.

No admission source was modified. All114 protected artifacts, eight foreign
files, stable builds, earlier previews and unrelated preexisting files were
checked unchanged. No real settings/saves were opened. No cleanup, staging,
commit or push.

## Single manual capture

1. Open the preview URL in three Safari instances, without `netRole`.
2. HOST selects Create Game; the other two select Join Game. Enter a new race.
3. Once all three are in the world, HOST presses **Esc once**.
4. If blocked, wait a few seconds for ownership/wait snapshots. Do not choose
   Quit Race or Restart, and do not attempt repeated corrective inputs.
5. Download **all three complete logs before reloading**, including if pause
   unexpectedly works. Identify machines from their native fields, not filename
   suffixes. Preserve the first/last key events and all final summaries.

A stable cycle would require matching CS identities/generations, observed
owners/depth and opposite threads still at stage2 (or VM stage4/9), with native
send/callback context and fresh clock/transport evidence. If that graph is not
present, inspect the first missing scope return/prior-observer or provider
checkpoint instead. Do not infer deadlock merely from music, a frozen frame,
legacy12/12 totals, a stale owner or successful component tests.
