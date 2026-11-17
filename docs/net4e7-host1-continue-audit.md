# NET-4E7 — HOST1 Continue audit, three native machines

## Conclusion

**HOST1 retains the VM while waiting for an ACK that the original receiver
cannot publish without that VM.** Both CLIENT1 paths now complete; the HOST
remains in `4a6ab0`, phase1, actual peer1, depth1, with queued contenders.
Its identified receiver is stopped at VM readmission; both TCP queues grow
while recv/peek/consumed counters stop. This is a demonstrated VM-admission
dependency, not evidence of a FIFO defect or a need to change the EA protocol.

The original CLIENT reply calls execute once, return with EAX1 and are followed
by native phase1 return, pause-clear and world entry. Queued reply arrival is
supported by the successful native send path and ordered subsequent TCP traffic.
**The queued bytes are not decoded as ACK1 in the HOST logs:** no phase1 callback,
ACK1 publication or consumption occurs there. A raw dump of the pending reply
prefix is absent; do not describe those queue totals as captured six-byte ACKs.

A narrowly conditioned **HOST1-only** experimental admission is justified:
`4c58af → sub_4a6a10(20,1)`, HOST pending PC `4a6ab0`. It is a proposal, not an
implementation or successful N-player Continue validation. CLIENT1, HOST9,
CLIENT9, Runtime8 and every other admission stay unchanged in this audit.

References: [NET-4E5](net4e5-continue-phase1-audit.md),
[NET-4E6](net4e6-client1-continue-admission.md),
[NET-4E6C](net4e6c-network-matrix-preview.md),
[HOST9](net4e4-host9-continue-admission.md),
[stable NET-2M](net2m-continue-admission.md).

## Inputs, identities and completeness

All three attachment paths were read completely and copied byte-for-byte to
ignored `local/net4e7-review-v1/`. A Downloads wildcard did not enumerate them;
the exact supplied paths were accessible. H/C1/C2 references below are
one-based original file lines, not reordered/merged lines.

| Label / suffix | Native identity | Bytes / lines | SHA-256 |
| --- | --- | --- | --- |
|H / `browser-log-3.txt`|HOST machine0, count3|1803265 /998|`aefaaf6188f90fbbbfd3bb81bd1cbc1c18bb68769d882a5f6700c63c3d20fb6e`|
|C1 / `browser-log-2.txt`|CLIENT machine1, count3|1577935 /1015|`9d72ed48af3e334837a2068bda173368f15b6ca87d9f3c50c72b911a2b59e8da`|
|C2 / `browser-log.txt`|CLIENT machine2, count3|1407027 /1004|`7f82b360ce09180270ccbd2fc8408bf37d49947a32bbc996185eb575d3256f17`|

Build is `nfs3-net4e6-client1-preview-20261114T212558Z`. Native membership is
`[0,1,2,-1,-1,-1,-1,-1]`. HOST peer1/peer2 records are `7a22e8`/`7a2354`.
Their virtual streams65549/65550 map to C1/C2 stream4, independently supported
by distinct directional byte totals and rolling hashes. Connection addresses,
stream IDs, native machines and runtime thread IDs are separate namespaces.
The main thread ID7639880 recurring in three Safari instances does not identify
a shared VM.

The complete post-pause E4/E6/E2B console sequences equal their latest `recent`
histories, without gaps or drops. E4 event counts are H28/C1 20/C2 20; E6 counts
H0/C1 15/C2 16. E6's zero HOST events are expected until a phase1 callback or
native return actually occurs; the existing E4 events still observe HOST1.
General transition drops/invalid counts and inherited barrier drops are0.
The historical first32 milestone buffers have omissions; their old contents
must not be mistaken for missing current events or current Continue ACKs.

There is **one pause activation per machine**, observed by several channels.
Final JSON matches the last periodic publication. Download's final snapshots
are cached, not fresh synchronous guest reads. Events carry local monotonic
measurement timestamps; cross-Safari clock origins are not calibrated, so
inter-instance differences below are not network latencies.

## Verified native contract

Pinned Modern PE:1698304 bytes, SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Fresh read-only verification matches **1140 instruction encodings in13 whole
functions** against the PE and independently decodes each with installed
Capstone. No translation or artifact is regenerated.

| Original location | Meaning |
| --- | --- |
|`4c588d → 4c5892`|HOST `(20,9)` and actual return in action1 of `4c5720`.|
|`4c5894` / `4c5899` / `4c589f`|Set EDX1, clear `56010c`, clear `7d36c4`.|
|`4c58a5 → 42d800`|Original reset, preserving EDX through its original helpers.|
|`4c58aa` / `4c58af → 4c58b4`|Set EAX20, call `4a6a10` with EDX1; only after return does action1 set EAX1 and return to its caller.|
|`4a6a10..4a6a58`|Save phase at `[EBP-4]`, build deadline `nativeClock+(timeout<<7)` and original four-byte type4 body. EAX/EDX are register arguments, not stdcall stack parameters.|
|`4a6a74 → 4a60e0`|HOST broadcasts the original phase1 request to its live peers.|
|`4a6ab0`|HOST waits using actual ESI1..N−1. Live connection `[7a21f0+4*ESI]+0x24`, zero gate `[7a22ca+2*ESI]`, expected ACK `[7a22ba+2*ESI]`.|
|`4a6b3f..4a6b74`|Original critical section, phase recheck, clear matching ACK at `4a6b60`, then advance ESI. Inactive/cancel/timeout branches remain distinct native exits.|
|`4a6c40 → 4a6650 → 4a6c84`|Original HOST type4 callback maps the source connection to its peer and writes that peer's ACK word; callback returns at `4a6cdd`.|
|`4a6b87 → 4a6c12 → 4a6c33`|CLIENT waits for request1, clears it, then calls original `4a60e0` with HOST record `7a22e8`, payload length4.|
|`4c5a11`, `4c4c2b/31`, `4c4c37`|Actual CLIENT phase1 return, original input-disable/pause clears, and observed following PC.|

`4a60e0` CLIENT-Server path checks cancellation/connection, calls
`4f5310 → 512770` to send through the live native connection, and has native
failure/retry/cancel handling. The immediate successful route preserves the
nonzero send result through `4a61de..4a61ec`. In this capture the CLIENT
phase1 epilogues retain EAX1, cancel0; this is stronger than merely observing
the pre-send CALL. It is not a general rule that any barrier EAX value is a
success BOOL: HOST's normal epilogue can leave the machine count in EAX.

Original `4f6640` peeks framing/payload, invokes the callback at `4f6746`, then
consumes the frame at `4f6769`. Thus a frame may remain queued while a callback
is in flight. Here callback1 has **not entered** on HOST; receiver state and
unchanged API counters locate the stop before native phase1 processing.
`EnterCriticalSection` (`src/lib/winapi/kernel32.cpp:211–219`) itself releases
and readmits VM; a generic callback-entry count alone would not prove completion.

Whole-function references in `build/net4e6-client1-profile-v1`:
`.30.cpp:29651` (`4c5720`),26609 (`4c4be0`),25864 (`4c48d0`);
`.27.cpp:12998` (`4a6a10`),13605 (`4a6c40`),10267 (`4a60e0`),11872 (`4a6650`);
`.42.cpp:1070` (`4f5310`),6928 (`4f6640`); `.49.cpp:5744` (`512770`).
Reset helpers are unchanged base `.7.cpp:12311/12728` and `.8.cpp:25867`.

**Address correction:** the observed world-entry marker is `4c48d0`, not
`4c4a10`. There is no executed-PC witness for `4c4a10`; in this PE that address
is inside the instruction starting `4c4a0e` (`mov byte [552858],cl`). It must
not be reported as a separately observed function/return. This does not
invalidate the clients' actual world-entry evidence below.

## Chronology and exact-once accounting

All times are2026-11-15 local measurement times expressed with their epoch
offset. Protocol relationships establish causality; do not compute network
latency by subtracting timestamps from different instances.

| Step | Original evidence |
| --- | --- |
|Runtime8/pause|All three record calls/exits/native returns1/1/1 and one native pause activation. HOST original ACK8 publications/consumptions are one per peer.|
|HOST9 succeeds|H939–958: peer1 callback/publication/consumption at01:37:41.09404/.09452/.09538; peer2 at.09684/.09710/.09782. H963: actual return `4c5892` at.09850. Handoffs60.|
|HOST enters1|H965: `4c58af`, EAX20/EDX1 at.09880; H972 retained native event: broadcast body `04000100` at.09890. H966: `4a6ab0`, peer1, at.09910.|
|C1 progresses|C1 943/947–950: CLIENT1 enters after CLIENT9/reset;19 actual handoffs in aggregate. C1 954–966: callback1, request publication, consumption and original reply CALL. C1 968: original epilogue EAX1;973: actual `4c5a11` return at.10314.|
|C2 progresses|C2 940/944–948: CLIENT1 enters after CLIENT9/reset;6 actual handoffs. C2 951–964: callback/request/consume/reply. C2 966: original epilogue EAX1;971: actual return at.10380.|
|Clients leave pause|C1 975–977: flags clear at `4c4c37`, then `native-world-after-resume` at `4c48d0`, .10392. C2 973–975: same path, world entry.10456.|
|HOST does not follow|H972/981/990: repeated phase1 wait, clock10086, zero ACK1 and growing VM hold; no HOST `4c58b4` return or resume marker.|

| Endpoint / original operation | Recorded count, per peer where relevant |
| --- | --- |
|HOST ACK9 callbacks/publications/consumptions|Two callbacks; publication `[0,1,1,0,0,0,0,0]`, consumption identical.|
|C1 / C2 request1 publication, consumption, original reply CALL, native epilogue/return|Each1/1/1/1/1. E4 and E6 observe the same native execution; **do not add their counters**.|
|HOST Continue ACK1 callbacks/publications/consumptions|0 callbacks, publication `[0,0,0,0,0,0,0,0]`, consumption identical. No ACK1 has yet been accepted or consumed natively.|
|Inherited barrier calls/exits|HOST15/14; C1 15/15; C2 15/15. The missing HOST exit is Continue1.|
|Native exceptional outcomes|Timeout/inactive/cancel branches0 on all three.|

Global phase1 callback totals HOST4 / C1 3 / C2 3 include startup history.
The clients add one Continue1 callback each; HOST adds none after the pause.
They do not establish four HOST Continue ACK1 publications. Dedicated post-pause
histories/counters have no gaps, agree with each other and avoid counting cached
final snapshots as new executions. No duplicate phase9 publication/consumption
or duplicate client Continue1 execution is observed. Exact-once HOST ACK1
acceptance remains an acceptance requirement for a future correction, not a
result that can be asserted when its current count is0.

## Transport, pending bytes and receiver

| Native link | Last HOST TX = CLIENT RX, hash | HOST consumed after9 | HOST queued progression |
| --- | --- | ---: | --- |
|peer1 `7a22e8`: HOST65549 ↔ C1:4|17119, hash2156494835|3344|1158 →2438 →3718|
|peer2 `7a2354`: HOST65550 ↔ C2:4|16713, hash1597307545|2734|1134 →2414 →3702|

HOST snapshots H923/972/981/990 correspond to measured01:37:39.883,
44.883,49.883,54.883. Before Continue, RX=consumed3338/2728 and queues0.
After original ACK9, consumption advances by exactly6 to3344/2734, then stops.
First post-Continue RX is4502/3868, final7062/6436. Transport dead0, all
connected-stream errors0. The later queue is **reply plus further traffic**,
not an isolated six-byte snapshot.

From H972 onward recv/peek counters are fixed at1131/754 and936/624,
respectively. CLIENT queues remain0; both consumed the new requests and
continued sending original traffic. CLIENT final TX6342/5012 is **not** the
same-time measurement as HOST RX7062/6436; the host capture is later. Do not
interpret that difference as duplication/loss or compare unlike-time hashes.

The log does not retain the raw ACK1 reply prefix at its arrival. Its receipt
is inferred from the successful original reply send, verified live mapping,
ordered EA/TCP/relay path and later bytes queued on that same no-error stream.
The original sender/relay do not bypass an earlier accepted reply to deliver
later stream data. This supports queued reply arrival; it is **not** a claim
that a raw ACK1 packet was printed, decoded or published on HOST. The exact
unused payload byte and packet-level duplicate absence are not recoverable
from cumulative totals alone. No new protocol state is inferred from a byte
count or virtual address in isolation.

HOST's identified receiver thread135750056 (native entry `4df730`) processed
both ACK9 callbacks; its last native event is the second callback epilogue
`4a6cdd`. The transport witness is stage3 with wake2566/readmitted2565.
Together with no later callback1/API consumption, this is a current outstanding
VM reacquisition, not merely an old stage4 marker. Another thread's old latest
snapshot is not evidence that it currently owns VM.

At the latest measured main-thread snapshot (H990, repeated cached at H995):

```text
main runtime thread / VM owner 7639880, native entry 4f7fa0
PC 4a6ab0; EBP 17947872; ESP 17947864
expected phase1; ESI1; ACK[1]=0; gate[1]=0
native clock10086; deadline12646 =10086 +(20 <<7)
VM depth1; contenders3; continuous hold13775.800 ms
cancel0; no timeout/inactive/cancel branch
```

Earlier post-Continue snapshots show the same wait and frozen clock with a
growing hold. The final Download repeats a cached snapshot;13.776 seconds is
the directly measured hold, not a claim about unobserved time after it.
Wait/hold durations overlap across threads and are not added.

The dependency is now explicit: HOST main waits for the native ACK word;
the receiver needs VM to run its original publisher; HOST keeps VM while
polling. Native timer threads also cannot advance that clock normally.
This does not establish a broken timer or FIFO queue. CLIENT clocks/world
entry and resumed input traffic do not establish sustained three-player racing
while HOST is still stopped.

## Comparison and strictly limited proposal

NET-4E5 stopped earlier: both CLIENT request1 frames were queued, no reply1 had
been emitted and HOST queues were empty. That evidence justified CLIENT1 only.
Here those original client paths complete and HOST's consumption stops after9:
this is the previously deferred **HOST1 side**, supported by new evidence.
HOST9 is complete, has left its scope, and is not to be widened or modified.

Stable N=2 already audits `4c58af,(20,1),HOST,Continue` in
`experiments/net1/barrier_admission.h:30`; its implementation at151–175 requires
native count exactly2. E6 only wraps CLIENT1; without that scope it delegates
to E4/E2B/Loading/stable policies. E4's only new HOST scope is9 and has already
exited. Thus N=3 HOST1 has no authorized handoff. No policy accidentally failing
its existing contract needs to be relaxed globally.

Proposed next increment, **not implemented**:

1. One experimental HOST1 scope at original `4c58af → (20,1)`, pending PC
   `4a6ab0` only. Explicit caller context, no fabricated x86 return address.
   Preserve N=2 delegation. The native loop supports peers1..N−1 and bounds3..8;
   real causal evidence here covers N=3, so other N need separate component/
   guard coverage before claiming general acceptance.
2. Bind original HOST9 return `4c5892` and completed original reset `4c58a5`
   to the same app/CPU/FS/thread, caller frame, current pause observation and
   frozen membership. Refuse stale/nested/reentrant/missing provenance. Do not
   require a fabricated EAX1 from the HOST barrier or use diagnostic counters
   as replacement native state.
3. Require native HOST, TCP provider2, session3, Client-Server1, cancellation0,
   original multiplayer mode, pause1/input-disable1, control `56010c==0`, correct
   phase frame/arguments, and actual ESI peer in1..N−1. Validate the live mapped
   native108-byte records, identity and lifetime. Require gate0 and ACK!=1.
4. Require actual VM owner/main entry, depth exactly1, real contenders and a
   successful nonblocking ownership sample. Reuse **only** the audited graphics
   retirement / outer release / FIFO readmission mechanism. Preserve CPU and
   original frame words, cancellation and no guest pointer across release.
5. No handoff outside this context, with satisfied/gated ACK, wrong role/site/
   arguments/session, recursive depth, absent contender or invalid membership.
   Do not change CLIENT1, CLIENT9, HOST9, Runtime8, transport or EA data.

Required acceptance before calling a future fix successful: genuine callbacks
for peer1/peer2, ACK1 publication and consumption once each, native HOST
`4c58b4` return, pause clears and all three clocks/world/presentations progress.
Test both arrival orders, negatives and N=2 isolation; retain memory/ABI/FIFO,
graphics/resources, relay, launcher/persistence/Download regressions. A harness
must execute original callbacks/messages; if the known full-world bootstrap
limit prevents the complete cycle, report that limit instead of manufacturing
pause/provenance or ACKs. Final acceptance still requires three real Safari
instances and a repeated Esc→Continue cycle.

No further generic manual capture is required to justify this proposal.
Packet-level raw-prefix verification, if desired, is narrower than another
race replay; the present report does not invent it. No Node/WASM reproduction,
compilation, Safari run, new instrumentation, functional change or preview is
performed in this audit.

## Reproducibility and preservation

Private `parse.py` / `checks.py` verify identities, complete console/history
sequences, dedicated counters, single pause, exceptional outcomes, native
return/world markers, link hashes, outstanding receiver reacquisition and
HOST wait. `native_audit.py` retains all byte/Capstone checks and native
assembly. These are read-only analyses of copied logs and the local PE, not
synthetic execution. Results: `audit-checks.json`, `native-audit.json`,
`identities.json`, `log-manifest.json` and line-numbered original copies.

Only this report is added to nonignored project files. Production, policies,
baseline N=2, graphics/FIFO, native protocol/ACKs/callbacks/registers/stack,
physics/clocks and saved data are untouched. Protected artifacts, prior previews
and unrelated files are fingerprinted; no cleanup, Git staging, commit or push.

Final fingerprint checks: all 114 protected artifacts and eight unrelated files
match; all 982 preexisting nonignored files match the initial snapshot. An
additional 23 preview/probe artifacts also match their manifests. `git diff
--check` passes. The existing working-tree changes remain intact.
