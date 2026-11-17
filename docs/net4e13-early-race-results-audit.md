# NET-4E13 — Early Quit Race → Race Results, two-machine audit

## Conclusion

**The last recorded failure is HOST VM retention in native barrier11, before
Finish7 and results. It is not an unexplained post-Continue world freeze.**

HOST enters `sub_4a6a10(20,11)` with original caller action **ESI=3**, identifying
the verified `4c594c` path. CLIENT receives/publishes11, sends its original reply,
returns from11 and enters Finish7. That six-byte reply arrives at HOST, but its
receiver remains between transport wake and VM readmission. HOST's main thread
retains VM at `4a6ab0`, depth1, with three contenders, zero ACK11, a stationary
native clock and increasing uninterrupted hold. Its type4 dispatch and native
receive-consumption counters stop.

The existing admission table has **no rule/scope for `4c594c`**. Therefore the
known pending-PC hook cannot yield on this action3 call. FIFO cannot admit the
receiver until the owner releases VM. The causal chain is established by the
real logs plus native code; no new protocol, timer or FIFO defect is required
to explain the observed stop.

The narrowly justified future candidate is **HOST only, N=2, original action3,
`4c594c → (20,11)`**, with all existing ownership/context/pending guards. It is a
proposal, not an implementation or proof that the later results lifecycle works.
No CLIENT11, action5/other11 site, N>2 or results34/35 admission is justified here.

## Inputs, identities and session separation

Both supplied original files were read completely. H/C line references below
are their actual line numbers. No previous capture is substituted.

| Label | Original filename suffix | Bytes / lines | SHA-256 |
| --- | --- | --- | --- |
|H|`browser-log-2(1).txt`|3,693,091 /1,152|`aaac8c595650c3c42b3a1542e91b5df8a3b21377cc89f3070d3492cce066a1fb`|
|C|`browser-log(1).txt`|8,413,419 /1,856|`04b568e76f3cad2eefb08fa85b69dd8b5c7c1c15b69891425ac777919329c038`|

Common prefix/build:
`nfs3-net4e10-ready-atomic-preview-20261115T022620Z`.

Native lobby state establishes H=`host=1,localMachine=0,machineCount=2`,
C=`host=0,localMachine=1,machineCount=2`, slot mapping
`[0,1,-1,-1,-1,-1,-1,-1]`, Client-Server topology1. These identities also agree
with the final main-thread `hostRole` values and opposite Runtime8 request/ACK
behavior. Older receiver snapshots with `hostRole=1` in C belong to earlier
initialization/session history; they do not make the final session two HOSTs.

These logs include multiple attempts: race observer session3 on H corresponds
to session5 on C in the final shared attempt. Their observer counters have
different earlier histories. Final world ticks739, matching native barriers,
times and reciprocal stream hashes identify the common last sequence.
Do not compare cumulative52 and87 calls as if both browsers had identical past
sessions. Current H stream65557 corresponds to C stream10, not earlier streams.

Observed final configuration is1920×1080, High car/rear/horizon/effects, Full
distance, mirror enabled. This audit changes no setting or performance policy.
Times below are UTC. Embedded native/observer timestamps are used instead of
delayed snapshot publication; millisecond cross-browser differences are not
calibrated network-latency measurements.

## Chronology of the final shared attempt

| Time UTC | HOST evidence | CLIENT evidence / meaning |
| --- | --- | --- |
|03:04:11.007–.043|Original readiness calls1/1 complete, H1024|Same readiness returns, C1743|
|03:04:11.260–17.876|Resource15/16,23/24,31,13,3/4,5/6 complete, H1024–1066|Matching original calls/returns, C1743–1760|
|03:04:23.344–.358|Runtime8 completes and native pause activates, H1078|Same original8/activation, C1772|
|03:04:26.049–.077|Continue9 then1 return; original `4c4c37` continuation, H1078|Continue9/1 return, `4c5a11/4c4c37`, C1783|
|03:04:31.818 /33.624 publications|H interval has306 world entries and306 presentation requests|C interval still has230 world entries and345 presentations; intervals differ, not a speed comparison|
|03:04:32.350–.36454|Second Runtime8 completes; target370 consumed; native pause1, H1099/H1097|Request8→reply→return; pause1 at32.364, C1793–1794|
|03:04:33.127–37.81676|Down/Up/Enter events traverse browser, SDL, VM and native dispatch; final Enter-down37.81338→stage15 at37.81676, H1097/H1107|No claim that CLIENT selected the local menu option|
|**03:04:37.83436**|**`4a6a10` entry EAX20, EDX11, ESI3**, H1108 retained event|Proves the original HOST action3 branch, not action4 or an inferred UI label|
|37.83440|Original `4a60e0` broadcasts payload`04dc0b00`, H1108|—|
|37.84022–.84068|HOST waits for peer1|Original `4a6c40` sees identical request; `4a6ccd` publishes request11, C1812|
|37.86000–.86012|No original ACK11 processing observed at HOST|CLIENT enters `(20,11)` with request11; clears it, sends`04000b00` at37.86004 and reaches native return`4a6c38`, C1812|
|37.86076–.86708|Still blocked before coordinator return|CLIENT pause reason changes3→0→1, C1811: leaves pause into outside-race/teardown, not successful results display|
|37.97520|Has not entered Finish7|CLIENT enters `(120,7)` at`4c556e`, C1812–1813|
|03:04:41.794–05:01.749 samples|Same pending11 PC, clock16414, ACK0, depth1,3 contenders; hold3.960→23.915s|CLIENT remains in7, but its clock/receiver/timers progress; no HOST request7 arrives|

Thus the recorded final attempt is not literally an uninitialized first-world
frame: it includes a successful Pause/Continue before the failing results action.
This qualifies the user's “immediately after starting” description with the
actual captured sequence, without inventing additional menu navigation.

The final Enter-up at37.91568 is observed at stages10/11/12 but not13–15.
`GetMessageA` records stage12 **before** VM readmission and13 afterward
(`src/lib/winapi/user32.cpp:325–337`). This supports input waiting behind VM
retention after the selected action; the Enter-down that caused action3 had
already reached native dispatch. The failure is not explained by a lost initial
menu input. Key events do not directly log the button text; the user's selection
and verified native action3 establish the POST path together.

## The six HOST bytes are the original reply11

Cross-layer evidence identifies them; their length alone would not:

| Direction | Pre-operation count/hash | Original framed bytes | Post-operation count/hash |
| --- | --- | --- | --- |
|HOST TX / CLIENT RX|46468 /2512286697|`00 04 04 dc 0b 00`|46474 /3435210878|
|CLIENT TX / HOST RX|8474 /1101446455|`00 04 04 00 0b 00`|8480 /922334772|

`4f7030` adds the original two-byte big-endian length4. The four-byte bodies
come from real `4a60e0/4a6c40` events above. Extending each pre-operation FNV-1a
hash with its six captured bytes gives exactly the post-operation hash. Opposite
directions' counts/hashes also match at both endpoints. Padding`dc/00` is
observed original data, not normalized or invented.

H1098 (03:04:36.820): consumed=RX8474, queue0, recvCalls2913.
H1108 (03:04:41.822) through H1144: RX8480, **consumed8474/queued6**, recvCalls2913
and readChecks8680 remain unchanged. There is no later consuming recv or peek
progress. C1793→1812 receives/consumes exactly the additional HOST six bytes;
its recvCalls3540→3543 matches native peek/framing consumption. Its final queue
is0; both streams remain established, error0, transport dead0.

CLIENT records one request11 publication, one original reply and one return in
the recovered sequence, with exactly one six-byte TX delta. No duplicated reply
is needed or observed. The unread HOST queue was not directly hex-dumped; its
identification rests on the combined native body, frame, count and hash evidence.

## Exact wait and first missing progress

At H1144's latest native sample,03:05:01.74944:

* PC=`4a6ab0`, expected11, waiting peer ESI1, ACK/gates arrays0.
* Main runtime thread7673656, guest entry`4f7fa0`, owns VM at depth1 with3
  contenders; uninterrupted hold **23914.739746ms**.
* Native clock`79c1a4=16414`, deadline18974. Difference2560 is the original
  `(20<<7)` at128Hz. That clock remains unchanged across fresh pending samples;
  the native deadline cannot expire while its timer thread cannot enter VM.
* Current receiver139380816, guest entry`4df730`, is at transport-wait stage3:
  wake4956 versus VM-readmitted4955, unchanged through the final snapshots.

`experiments/net1/guest.cpp:300–307` records stage3 after the transport mutex is
released and immediately before `lockContext`. Therefore this witness identifies
**VM readmission**, not transport wait or an inferred ordinary-CS owner.
The old receiver135110992's stage4 is stale history, not the blocked receiver.

The **first expected native progress missing** is HOST type4 dispatch/callback11
after real transport receipt, followed by `4a6c40 →4a6c84` ACK publication.
HOST's exact type4 dispatch counter stays52 from H1098 through H1144; ACK11
remains0. Main cannot execute the matched ACK-clear/return route, and cannot
reach its subsequent Finish7. CLIENT legitimately waits for that absent request7;
its already validated Finish7 admission is active, not the first failed stage.

CLIENT C1848 remains at`4a6b87`, expected7, clock39387/deadline52113. Its clock
was36753 when7 entered and continues advancing, with short VM holds and an
active receiver waiting for more transport. These different PCs/phases are the
expected downstream dependency from HOST's missing11 completion, not evidence
that the CLIENT ignored request11.

Fresh five-second measurements confirm execution versus rendering:

| Participant / interval endings UTC | World / presentation / triangles | Completed timer callbacks |
| --- | --- | ---: |
|HOST 03:04:46.820,51.821,56.822,05:01.822|0 /0 /0 in each|0 in each|
|CLIENT 03:04:43.625,48.625,53.625,58.625|0 /0 /0 in each|640 in each|

These are actual interval counters, not repeated race-clock publications. Last
race-clock samples (H03:04:35.24636,C37.77472; ticks739) are stale afterward and
do not measure active simulation during the wait. Presentation counts are API
requests, not certified unique visible frames. No fatal WASM/abort diagnostic
appears. The observed image freeze is explained by blocked native progression;
no render-only defect or timing adjustment is demonstrated here.

## Verified original contract and policy gap

Pinned Modern PE SHA-256:
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
This audit matched/decoded4564 instruction records across23 translated function
bodies against PE bytes. Analysis outputs are private under `/tmp/net4e13-native/`
and `/tmp/net4e13-review/`; original logs are not published.

| Function / source anchor | Verified path |
| --- | --- |
|`4b6930`, `build/glide3-graphics-defaults-profile-v1/nfs3hp.28.cpp:43665`|Authentic `quitto.mnu` binds `PSE_QUITTOPOST`→`4b6890`, MAIN→`4b68d0`. Original confirmation`4b6810/4b67b0` supplies UI result12/11 respectively.|
|`44bac0`, `.14.cpp:12993`|`44bd0b` maps12 to action3; `44bd1b` maps11 to action4. UI result11 is not barrier11.|
|`4c4be0`, `build/net4e8-host1-profile-v2/nfs3hp.30.cpp:26610`|Calls UI at`4c4c07`, coordinator`4c5720` at`4c4c0c`; action3 branch`4c4cee` follows only after the coordinator returns.|
|`4c5720`, same `.30.cpp:29652`|Dispatch table`4c5704` maps action3 to`4c5924`; EDX11/EAX20 at`4c5942/47`, CALL`4c594c`, original next PC`4c5951`, then reset and return action3. Entry witness ESI3 is captured before barrier prologue overwrites registers.|
|Alternate action5|Also calls `(20,11)` at`4c5991`, but sets **ESI1** at`4c598c` and later cancellation. It is not the observed ESI3 call and must not gain permission by ID/PC coincidence.|
|`4a6a10`, `.27.cpp:12999`|HOST sends original4-byte request and loops at`4a6ab0` until peer ACK, cancellation/live-connection or native deadline branch. CLIENT consumes request and sends its own reply at`4a6c33`, returning at`4a6c38`.|
|`4a6c40`, `.27.cpp:13606`|HOST maps source connection through`4a6650`, publishes the received ID at`4a6c84`; pending HOST matches/clears at`4a6b60`, then exits normally.|
|`4c64e0→4c5560`, CALL`4c556e(120,7)`|Original input teardown after exiting the world path. CLIENT is here; HOST has not returned from its coordinator.|
|`455410→4c7ea0`, original calls`4c7ed7/4c7f77`|Later results34/35 are separate dependencies. These logs do not establish their success or a blocker there; do not preemptively grant them.|

The final wait PC is directly observed. Caller`4c594c` is established from the
PE control flow plus the actual `(20,11),ESI3` entry registers; there is no
explicit11 callsite event or x86 return-address inference.

`experiments/net1/barrier_admission.h:19–39` registers Finish7 and HOST32,
but neither`4c594c` nor11. Generated `.30.cpp:30307–30314` has a plain original
CALL there, unlike scoped32. N=2 delegates through the unchanged experimental
layer chain to this legacy authenticated policy. With no valid11 scope, the
pending hook cannot grant a handoff. This is the missing compatibility boundary;
it is not evidence that the original Windows protocol needs changing.

The same header's `phases[]` also omits11 from diagnostic callback/return
accounting. H's final **52/52** means all *instrumented* calls completed, even
while the uninstrumented11 remains pending. C's **87/86** includes pending
Finish7 (5 calls/4 returns). Phase11 absent from `callbacks[]` is not a claim
that the CLIENT callback did not run: the generic transition capture proves it.
Dedicated counters are cumulative over all earlier sessions; rings are bounded.
No deduction above relies only on a missing console line or ring-cap turnover.

## Comparison and uncertainty

The supplied pair itself contains two successful earlier HOST32→Finish7 exits:
03:03:28.17778→28.32582 and03:04:02.92074→03.07946. CLIENT Finish7 returns at
28.32538 and03.07902 respectively. Those confirm the different route remains
functional in these records, without validating POST/action3 or results.
Prior [NET-3A](net3a-early-quit-barrier32.md),
[NET-2P/R](net2r-hot-pursuit-client-barrier7.md) and
[NET-2S](net2s-host-race-summary-barrier33.md) cover distinct audited boundaries.

Unlike [NET-4E11](net4e11-post-continue-freeze-audit.md), here the final native
wait and sustained VM ownership are fresh and explicit; HOST timers stop and
the receiver is specifically waiting for VM. E11 had five completed cycles and
continued timer/VM progress while ordinary-lock ownership was missing. Its
possible input-CS/TCP-CS inversion is **not needed to explain E13** and is not
proved by these logs. No FIFO failure, packet loss, duplicate ACK, full transport
window or general keyboard/render failure is demonstrated here.

What remains unproved: a controlled release test for this exact native caller;
successful subsequent HOST7/CLIENT7 and actual results34/35/UI; every departure
role/order; and N=3 results behavior. This audit has enough evidence to propose
the narrowly scoped HOST11 boundary, not to declare Race Results fixed.

## Minimal next change proposal — not implemented

Only in a separately authorized experiment:

1. Authenticate exact native CALL`4c594c`, timeout20, phase11, original **HOST
   action3/ESI3**, N=2, established TCP Client-Server context. Reject action5's
   `4c5991`, CLIENT11 and every other phase/caller. Do not infer provenance from
   a fabricated x86 return address.
2. Reuse existing scope/application/CPU/FS/thread/frame, role, cancellation,
   peer1 live connection/gate/unsatisfied ACK, actual VM owner, recursion exactly1
   and real-contender guards; reuse graphics retirement and FIFO readmission.
   Never write ACK/request/clock or alter the original return condition.
3. Add bounded per-operation11 request/callback/publication/consume/return and
   exact`4c5951` continuation witnesses. Observe following7 and any first later
   wait separately. No broad CS instrumentation is necessary to establish this
   already-localized VM-retention stop.

Required controls: wrong callsite/20/11/action/role/N, satisfied ACK, gate,
cancel/closed/reused connection, wrong CPU/FS/frame/thread, depth0/2, no
contenders, reentry and termination. CPU/stack must survive handoff, while
legitimate callback effects remain native. No scope enlargement to N=3.

Acceptance needs HOST receiver consume the one original reply, dispatch and
publish ACK11 once, matched native clear/return once, then both Finish7 paths
and real results transition; not merely fewer frozen frames. Validate the real
HOST POST/confirmation path in Safari after independent component/ABI/FIFO/
graphics-retirement controls. Compare existing Continue,32/7 and33 N=2 behavior;
for N=3 verify new rule grants0 and existing Loading/Runtime8/HOST9/CLIENT1/HOST1
guards/bytes remain unchanged. Existing N=3 E11 freeze remains separately open.

If later execution exposes34/35 or another wait, stop and audit that evidence;
do not extend this proposal by matching the same barrier function.

## Headless use and preservation

Executed only the pertinent existing capability gate:

```sh
python3 -B tests/net_scenarios.py --players 2 --scenario early_race_results \
  --output local/net4e13-coverage-gate-v1
```

Result **NOT_REPRODUCIBLE, exit3**, no VM/relay/components launched. This verifies
the declared harness limit, not reproduction or resolution of E13. No new
prepared race, component invocation, synthetic native state or broad regression
matrix was introduced. Read-only parser assertions verify roles, pending PCs,
stream/hash deltas and clock progression; original PE encoding checks passed.

Only this report is added. No code, admission, protocol, ACK, input, renderer,
clock, physics or synchronization changes; no browser, build, preview, cleanup,
commit or push. Preexisting work, protected artifacts and foreign files are
fingerprint-checked before delivery: all 1,013 preexisting nonignored files are
unchanged, all 114 protected artifacts and eight foreign files match, and the
additional NET-4D3/4D4B checks pass. Relative links and `git diff --check` pass.
