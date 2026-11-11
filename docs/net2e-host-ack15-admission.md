# NET-2E: narrowly admit the host receiver for ACK 15

Baseline: `bc0ec6e56afc4756eaa4cdd797607aed69c79cab`, `port-web`.
References: [NET-2C phase 1](net2c-phase1-admission.md) and
[NET-2D diagnosis](net2d-synchronizing-diagnosis.md).
No synchronization beyond barrier 15 or multiplayer racing is validated here.

## Implementation and exact scope

`prepare-net1-address-profile.py --host-ack15-admission` adds one pinned call to
`net1::hostAck15Admission` before original host pending instruction
`0x4a6ab0: 8d1436` in `sub_4a6a10`. It is a separate opt-in from
`--phase1-admission`. Removing this one insertion restores the input translation
byte-for-byte; neither the reference binary nor generated C++ is edited by hand.
The experimental manifest records both options explicitly. They remain off by
default, and only the separate NET-2E profile enables the new insertion.

The new helper requires **all** of these conditions:

| Guard | Required state |
|---|---|
| Native role and PC | HOST; exactly `0x4a6ab0` |
| Native transport/session | TCP kind 2; EA state 3 |
| Native frame | Mapped expected-phase dword `[EBP-4]`, exactly **15** |
| Native cancellation | Word `0x7a22dc` is zero |
| Remote machine | ESI in 1..7 and below current machine count |
| Confirmation/gate | ACK `0x7a22ba + 2*ESI` differs from 15; gate `0x7a22ca + 2*ESI` is zero |
| Connection | Mapped nonoverflowing connection and active dword at +0x24 |
| Ownership | Current thread owns VM; successful try-snapshot; recursive depth exactly 1 |
| Contention | At least one actual queued VM contender |

There is no admission for client PC `0x4a6b87`, for expected 16/23/31 or other
values, for completed ACKs, or for absent contention. Busy metadata skips this
opportunity. Nested ownership is preserved and counted rather than partially
released. These are not promises of progress for recursive or other wait paths.

The short `handoffQueuedVm` primitive is shared with NET-2C: try metadata, reject
no contender or wrong depth, call existing `unlockContext`, then existing
`lockContext`. Unlock invokes the existing graphics retirement before releasing
VM ownership; lock uses the unchanged FIFO. NET-2C's native guards are byte-for-
byte unchanged, and its original cases remain in the regression test.
NET-1's join handoff, import installation and shared mutex lock/unlock/admission
implementations are not changed.

No borrowed guest pointer/reference survives the boundary. CPU, stack, messages,
ACKs, buffers, cancellation and clocks are not written by either policy or the
shared primitive. The original following instruction rereads native data.
Cancellation and all subsequent branch ordering remain native; there are no
sleeps, artificial timers, pacing, transport changes or forced return values.

## Bounded observations for the two-Safari check

The existing cached `net2b-transition` / `net2b-transition-final` snapshots add:

* `hostAck15Handoffs`, counting completed new handoffs, and
  `hostAck15RecursiveSkips`. Only the first four handoffs print an immediate
  `net2e-host-ack15-admission` line. A handoff count alone does not prove ACKs.
* `resourceSyncMilestones`: first 32 native request/send/receive/publication/
  return events for identifiers 15 and 16, independently of the phase-1 history.
  Omissions are counted. Publications are observed after original stores at
  `0x4a6c8b` / `0x4a6ccd`; no test or adapter manufactures a publication event.
* The original `sub_49bab0` return at `0x49bc70` is also observed using a pinned
  passive insertion. Existing later entry/return milestones remain.
* ECX/ESI/EDI accompany existing registers, helping identify machine index and
  the original deadline. Existing repeated wait-PC samples retain expected
  identifiers, native clock, role, ACKs/gates, current VM hold/depth/contenders
  and live transport queues.

The first phase-1 history remains independent. Later phase-16 waits are observed
but never admitted by the new policy. A further wait/subsystem is reported from
the available native checkpoints rather than silently corrected. These snapshots
are bounded event histories, not complete instruction traces. Download keeps its
existing JS cache/try-lock design; no VM request is introduced on the click.

## Tests actually executed

The fixture generator extracts the original native pending iterations and EA
handler from the pinned Modern executable/verified generation. The production
passive hooks in the callback are also retained, so the export witnesses the
real native ACK store. An additional generated poll contains the actual NET-2E
insertion alongside unchanged NET-2C; no C++ output is patched manually.

Twenty of twenty repeated Node/WASM runs pass, each retaining the NET-2C/D cases:

* **Before:** 500 original polls with a genuinely queued FIFO receiver retain
  the VM and leave the six-byte replay of the user's phase-15 frame unconsumed.
* **After:** the production helper, and independently a test using only the
  derived poll insertion, admit actual adapter select/recv and original EA
  `sub_4a6440` -> `sub_4a6c40`. The current stream records RX=consumed=6,
  queued=0, one recv and readiness. ACK slot 1 becomes 15 through the original
  store; the original poll takes its Ready branch.
* The real post-store checkpoint appears in `resourceSyncMilestones` with
  host role and ACK 15. Observation drops and invalid observations are zero.
* Complete CPU bytes and 512 bytes around the main guest stack are unchanged
  across the helper's handoff. The release hook asserts current ownership at
  retirement, before the unlock.
* No handoff for a nonowner, wrong role/PC, expected 1/16/23/31, invalid frame,
  invalid machine/connection, inactive connection, closed gate, ACK already 15,
  no contender, or recursive depths 2 and 3. Exclusions preserve CPU/native
  state and stack. Queue semaphores establish interleavings; no arbitrary sleep.
* With pre-existing native cancellation, the helper does not act and the
  original poll takes Cancelled. Native `0x4a6451` also suppresses dispatch
  after cancellation; the harness checks that the phase is not published then.
  The earlier original client phase-12 cancellation regression also passes.

The first test run incorrectly expected publication during the cancelled host
case. The original dispatcher explicitly skips callbacks then. Only the test
expectation was corrected; failed logs remain preserved. This is not a change
to cancellation behavior in the game.

These bounded polls prove callback publication and the original branch decision,
**not** full native barrier return, loading or both Safari instances progressing
beyond Synchronizing. Those require the manual capture below.

Other passing checks: 14 profile/ABI-generation tests; 50 Glide3 CPU checks;
NET-1 guest/address/join/connect, NET-2A observer, FIFO, pause and current-core
Glide3 ownership/threads; native stream; real WebSocket relay on a separate
loopback port; temporary/persistent launcher, isolated persistence doubles and
log download. Storage tests do not access real user databases.

Existing GPU artifacts were rerun in Safari, separately from the new game build:
`contracts`, `driver`, `pattern`, `fixture` from
`nfs-glide3-graphics-validation-20261102-v2`. Normal THRASH initialization,
RGB565, ARGB1555, ARGB4444, depth, blending, lines, native raster/opaque canvas,
five Fog levels, LFB, presentation and cleanup pass their existing GPU oracles.
They are not a GPU multiplayer transition or Windows image-parity test. New VM
handoff ordering is checked by the rebuilt ownership/thread and native fixtures.
No game/menu navigation or race was automated.

## Build, isolation and reproducibility

Build: `nfs3-net2e-host-ack15-preview-20261109T231037Z`.
Separate staged artifacts under the existing HTTP8001 server; private temporary
MEMFS, persistence OFF, no IDBFS mounting, restoration or write. No resources,
relay process, principal URL or prior preview is replaced. The existing SDK's
pthread memory-growth and large data-bundle warnings remain; build/link succeeds.

Generation:

```sh
python3 -B scripts/prepare-net1-address-profile.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --output build/net2e-host-ack15-profile-v1 \
  --trace --join-trace --socket-abi --receive-trace --join-admission \
  --lobby-trace --transition-trace --phase1-admission --host-ack15-admission
```

Use a fresh ignored output directory when regenerating. The scratch Emscripten
build uses that directory for `NFS_NET1_ADDRESS_PROFILE_DIR`, the separate
`build/net2e-host-ack15-fixture-v1` for `NFS_NET2B_TRANSITION_FIXTURE_DIR`, and
`NFS_WEB_FLAVOR=net2e-host-ack15-preview`. Other validated build settings,
resources, backend and optimization policies remain unchanged.

Changed files in this increment: `experiments/net1/guest.cpp` / `guest.h`
(guarded helper and shared retirement/readmission primitive),
`transition_audit.h` (bounded evidence), `prepare-net1-address-profile.py`
(one opt-in insertion), `prepare-net2b-transition-fixture.py`,
`tests/net2b_transition.cpp`, `tests/test_net1_profile.py` (native/profile checks),
`cmake/Web.cmake`, `game_preview.html`, `glide3_temporary_launcher.cjs`
(experimental notice, passive activation observation and launcher checks), plus
NET-1/NET-2D documentation and this report. No shared graphical/physics code or
FIFO implementation changes. All prior pending work is preserved.

## One manual two-Safari validation

Release the old NET test sessions so their relay roles are free. Open:

Host:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2e-host-ack15-preview-20261109T231037Z/nfs3hp.html?netRole=host`

Client:
`http://127.0.0.1:8001/glide3-game-preview/nfs3-net2e-host-ack15-preview-20261109T231037Z/nfs3hp.html?netRole=client`

Reach the original TCP/IP lobby at `10.0.0.1`, prepare both players and attempt
Start once. At the next screen, or after about ten seconds with no progress,
download both logs and report the screen shown on each endpoint. No markers,
console, driving or complete race are needed.

Required evidence: host callback publication of ACK 15, consumption of its six
queued bytes, original barrier-15 return, and the next request/wait state in
both endpoints. Barrier 16 is deliberately unchanged: stop and document it if
it becomes the next block. No success beyond Synchronizing is claimed before
both real Safari instances demonstrate it.

Ignored evidence: `local/net2e-review-v1/`, including source snapshots from before
this increment, tests, failures, GPU logs and integrity checks. No cleanup,
commit or push; checkpoint `bc0ec6e` and all unrelated files are preserved.


Post-staging verification: HTTP8001 serves exact HTML/JS/WASM/manifest bytes,
data/symbol lengths and COOP/COEP headers. All 317 current build source
fingerprints match. All 54 protected prior artifacts (the original 49
plus five NET-2C artifacts) and eight unrelated file hashes match. The 317
NET-2C source fingerprints remain verifiable using unchanged inputs and the
preserved pre-NET-2E source snapshots. The new resource bundle fingerprint is
identical to NET-2C. Git remains on `port-web` at `bc0ec6e`, with an empty index
and all pending source/document changes uncommitted.


## Subsequent manual result: host ACK 15 completed, both wait at 16

The supplied real NET-2E logs (`browser-log-4.txt` host, `browser-log.txt` client)
now demonstrate 11 host ACK-15 handoffs, original callback publication of 15,
native ACK clearing/return and the next host request 16. Both endpoints remain
on Synchronizing. The six pending request bytes are on the client; its callback
for 16 cannot reacquire the VM. See [NET-2F barrier-16 diagnosis](net2f-barrier16-diagnosis.md).
NET-2E's host-15 objective has native runtime evidence; it does not validate a
complete transition or admission for 16. No production policy changes in NET-2F.
