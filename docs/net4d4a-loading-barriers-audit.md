# NET-4D4A — Native Loading/resource synchronization audit

## Result and scope

**The first blocked dependency is HOST admission for the original resource
barrier 15.** Both Safari CLIENTS have consumed request15, sent their original
responses and returned from that barrier. HOST has received both responses in
its virtual TCP queues but retains the VM at `4a6ab0`, preventing the original
receiver/callback from publishing their ACKs. CLIENTS then legitimately wait
for request16, which HOST has not yet emitted.

The isolated N-VM **source-loop component** reproduces this state for N=3,4,8
using unchanged admissions and real EA messages/callbacks. N=2 completes both
source-loop barriers with the existing two-machine policy. An independent
whole-Loading attempt fails explicitly at the harness's unavailable Loading UI
`444be0`, before those barriers. Neither that UI nor subsequent resource loading
has been simulated. The component/full-function distinction is material.

This task changes **no production source, admission policy, transport, relay,
clock or renderer**. It adds only a separate harness, checks and this report.
No browser is opened, preview created, race run, commit made or push performed.

## Inputs and reproducibility

Base: `port-web`, `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`, with the pre-existing
NET-4A–4D3 working changes retained. Reused investigations:
[NET-4C](net4c-n-player-race-sync-audit.md),
[NET-4D1B](net4d1b-native-frontend-bootstrap.md),
[NET-4D2B](net4d2b-client-vm-admission-harness.md),
[NET-4D3](net4d3-safari-n-vm-integration.md).

All three complete logs were read, not just their final snapshots. Roles are
identified by native HOST flag and local machine, not download suffix or name.
The common filename prefix is
`nfs3-net4d3-readiness-preview-20261113T123813Z-browser-log`:

| File suffix | Native role / machine | Lines | Bytes | SHA-256 |
| --- | --- | ---: | ---: | --- |
| `-3.txt` | HOST / 0 | 859 | 1,000,690 | `b0633bd437f6b1dc50a35c332a40fb60baaa7c98fe7dcdf7f24ccb98170568cf` |
| `-2.txt` | CLIENT1 / 1 | 859 | 884,875 | `8c53c786874ad9469dccd85f14a9a098a5883fee5d9a319c3ee5928dad88d952` |
| `.txt` | CLIENT2 / 2 | 847 | 794,034 | `6f2e8a4bbbd8b3e7a20bfa5b59ebf0935f05d7cac51c8d37fa8a18f55a01c470` |

The original Modern executable remains SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
An independent PE-byte check covers **1,121 instructions in 17 relevant
functions**, including callers, callback, send/dispatch, car predicates and UI
boundaries. Fixture generation verifies **50,707 original instruction encodings**
with zero mismatches, selecting931 native functions/registering936 methods.
Source anchors below refer to `build/modern-glide3-game-generation-1080-v1/`;
PCs and verified bytes identify the original instructions independently of lines.

Ignored local evidence: `local/net4d4a-review-v1/` contains complete parsed-log
inventories, deduplicated events, native-byte audit, harness results and integrity
checks. Raw Safari logs/player data are not added to version control.

## Original source-owner synchronization

| Function / source | Verified original behavior |
| --- | --- |
| `49acd0`, `nfs3hp.25.cpp:6493` | Calls `49bab0` at `49acdb`, then `(30,31)` at `49acea`. The latter is not reached in these Safari sessions. |
| `49bab0`, `.25.cpp:10640`, `49bac9..49bae3` | Displays Loading through `444be0(0x115)` and performs15 original `44b170` UI pumps before the source-owner network loop. |
| HOST `49baed..49bb0d` | Iterates source owner `i=ECX` from0 to native N−1; calls `4a6a10(EAX=60, EDX=15+i)` at **`49bb07`**. |
| CLIENT `49bb0f..49bb89` | Obtains its native local player slot through `4a6690`; gets the actual selected car ID through `439520`. For each source owner i, maps i to a player slot. Only the matching local slot can originate its car resource. All iterations still call `(60,15+i)` at **`49bb83`**. |
| `439530`, `.9.cpp:14563` | Tests actual catalog metadata via `439570/439680`; the return determines whether the local car requires the resource-transfer path. No test override substitutes a car or predicate. |
| `49bb56..49bb76`; `49b800/49b9b0`, `.25.cpp:9713/10314` | Conditional original metadata/chunk sends, with EA dispatch tags15 and16. These **message tags are distinct from barrier identifiers15/16**. |
| `49bb8b..49bc64` | Subsequent HOST redistribution with message tags17/18, synchronized using `(60,23+i)` at `49bc3b/49bc5c`. Outside the reproduced component and not reached by these Safari logs. |

N is the native machine count at WORD `7a2276`; local machine is WORD `7a2278`.
The generated original code accesses these via overlapping DWORD reads and
arithmetic shifts. Native HOST is WORD `7a22da`; session state DWORD `7a22e0=3`
is an established-session value, **not** resource barrier3 or a race phase.

For N=2..8, this source loop can use IDs **15..14+N**: 15/16 for two machines,
15/16/17 for three, through22 for eight. These are synchronization identifiers,
not a new message type per ID. Later redistribution23+i and barrier31 are
separate stages; nothing here validates their execution for N>2.

Crucially, source owner **i** is not HOST's peer-wait index **m=ESI** inside
`4a6a10`. For each resource owner i, HOST broadcasts a request and awaits all
eligible remote machines m=1..N−1. In Safari's barrier15, i=0 while the first
waiting m=1. CLIENT1/2 may therefore return15 and wait16 while HOST is still
consuming their responses15. This is consistent original protocol ordering.

## Barrier, framing and callback contract

`4a6a10`, `.27.cpp:12980`, saves caller ECX at `[EBP+12]` and expected EDX at
`[EBP-4]`. Its native timeout is `EAX<<7` against DWORD `79c1a4`, the 128Hz
native clock. Sixty therefore adds7680 ticks. This task does not change it.

1. HOST builds original payload `{tag4, unspecified padding byte, uint16LE ID}`
   at `[EBP-8]`, length4, then calls `4a60e0` at `4a6a74` with EAX0 (broadcast),
   EDX payload, EBX4. The framing path prefixes a two-byte big-endian length4:
   **six TCP bytes**. Padding is neither an opcode nor an ACK field.
2. The native receiver `4df730` must acquire the same VM before `recv`/EA
   dispatch. `4a6440`, `.27.cpp:11212`, selects the original type4 callback
   `4a6c40`, `.27.cpp:13560`; EAX identifies the original connection and EDX the
   payload. Existing transport/dispatch code is reused unchanged.
3. On CLIENT, `4a6cc7` publishes the requested ID into WORD `7a229c` under the
   original critical section. The loop at **`4a6b87`** tests for that ID, consumes
   it at `4a6c12`, and sends the original response at `4a6c33` to the native HOST
   connection record `7a22e8`. It returns at `4a6c38`.
4. On HOST, `4a6650` maps the source connection to native machine m. The callback
   publishes WORD `7a22ba+2*m` at `4a6c84` (observation checkpoint `4a6c8b`).
   HOST's loop at **`4a6ab0`** awaits that ACK or its original alternate exit
   conditions, consumes/clears it at `4a6b60/4a6b67`, and advances to the next
   remote peer. Gates are WORD `7a22ca+2*m`; liveness uses native connection
   pointer table `7a21f0+4*m` and connection offset`+0x24`.

Thus `49bb07/49bb83` are **CALL sites**, not the PCs spinning while blocked.
The receiver cannot publish an ACK merely because bytes reached JavaScript.
The native pump `4e7630(0)` inside the barrier does not release this host VM.

## Correlated Safari sequence

Both initial readiness barriers complete naturally on every endpoint:
`net4d3.calls=2`, `exits=2`, `closed=true`; HOST per-leg ACK publication/consumption
is `[0,1,1,0,0,0,0,0]`. HOST grants118, CLIENT1 grants31, CLIENT2 grants51.
CLIENT per-leg callback/publication/consume/reply/return counters are each1.
There are no native timeout/cancel/inactive-peer exits or dropped barrier records.

The table uses native-event monotonic timestamps relative to
`1794574660000 ms` (2026-11-13 around12:57:40 UTC). Event order is cross-checked
with actual TCP delivery; these are not calibrated cross-browser latency
measurements. Periodic message publication time is not instruction time.

| Offset ms | Endpoint / input line | Original event |
| ---: | --- | --- |
| −14.84 | HOST `-3:806` | Second readiness scope returns. CLIENT1/2 have also returned. |
| 204.92 | HOST `-3:807` | `49bb07(60,15)`; broadcast15 follows through native `4a60e0`. |
| 205.80 / 205.96 | CLIENT1 `-2:811–812` | Type4 callback15, then publication of request15. |
| 205.86 / 206.00 | CLIENT2 `.txt:807–808` | Same original callback/publication. |
| 206.76..207.22 | CLIENT2 `.txt:809–813` | Call15 → consume15 → six-byte send → native return/scope exit. |
| 207.28 | HOST `-3:808` | CLIENT2 response enters socket65540 queue; six bytes pending. |
| 207.34 | CLIENT2 `.txt:814` | Calls16 at `49bb83`; request16 not yet published. |
| 208.44..208.88 | CLIENT1 `-2:813–817` | Call15 → consume15 → six-byte send → native return/scope exit. |
| 208.96 | HOST `-3:809` | CLIENT1 response enters socket65539 queue; six bytes pending. |
| 208.98 | CLIENT1 `-2:818` | Calls16 at `49bb83`. |

Each CLIENT's six-byte send has FNV payload hash **1134783067**, matching its
HOST queue event. The original layout plus ID15 is consistent with reconstructed
`000404fb0f00`; the Safari log does **not** itself provide a raw six-byte dump,
and a hash alone is not unique byte proof. The additional independent evidence
is the actual callback/consume/send/return sequence, mapped streams and matching
whole-stream byte counts/hashes. In Node the raw original responses are captured,
with potentially different untouched padding (`bf` in the measured runs).
No padding is fabricated or normalized in the transport or native code.

HOST receives both original replies, but no HOST type4 callback15, ACK15
publication, consumption or barrier return follows. No HOST request16 is
observed. The first missed progress is therefore **between HOST receive queue
and native callback**, not a missing CLIENT response16 or a failed resource load.

### Last observed ownership and transport

| Endpoint | Actual waiting PC / ID | Main host-thread ID | VM depth / contenders | Observed hold | Clock / deadline |
| --- | --- | ---: | --- | ---: | --- |
| HOST | `4a6ab0` / 15, peer ESI1 | 7512552 | 1 / 2 | 20,545.66ms | 8036 / 15716 |
| CLIENT1 | `4a6b87` / 16 | 7508432 | 1 / 2 | 16,762.70ms | 7879 / 15559 |
| CLIENT2 | `4a6b87` / 16 | 7515376 | 1 / 2 | 14,728.68ms | 7741 / 15421 |

All main entries are original `4f7fa0`. HOST's active receiver entry is `4df730`,
host-thread135624976, stage3, wakes1710/readmissions1709. CLIENT receivers are
134964752 (1345/1344) and131310968 (891/890), also stage3. These are concrete
pending VM readmissions, not an assertion that a previously recorded stage4 is
currently waiting. Timer and receiver need VM progress; native clocks remain
unchanged in repeated post-stall samples, so their deadlines cannot expire.
Independent VMs' hold times are not summed.

| Link | HOST received / consumed / queued | CLIENT sent | HOST sent = CLIENT received/consumed | Matching RX / TX hashes |
| --- | --- | ---: | ---: | --- |
| HOST65539 ↔ CLIENT1 socket4 | 410 / 404 / 6 | 410 | 1601 | 195433995 / 2135515220 |
| HOST65540 ↔ CLIENT2 socket4 | 312 / 306 / 6 | 312 | 1195 | 4136057905 / 781484585 |

Both CLIENT queues are empty. Connection errors and transport dead count are0.
HOST ACK/gate arrays remain zero. Final native calls/exits are HOST3/2,
CLIENT1/2 each4/3: two readiness calls plus resource calls, not a new failure of
readiness. Snapshot records are cached/bounded and can be published later than
their embedded measurement; repeated histories/serials were deduplicated.
The last final export does not imply every field was sampled at download time.

## Why existing admission does not cover this wait

`experiments/net4d3/admission.h:69,127` only authorizes the two readiness CALLs
`49acb1/49acc0`. Outside their explicit scopes it delegates to the unchanged
NET-2/3 admission. Closure of its readiness epoch is expected, not corruption.

`experiments/net1/barrier_admission.h:103–177` preserves the old indexed resource
rules but requires **N exactly2**, source-loop index<2, and HOST peer ESI1.
With N3 all resource handoffs are consequently refused. Raising one constant
would be unsafe: source index, waiting-peer index, session membership, live
connection ownership and scope context are independent checks. FIFO only
arbitrates after an owner releases the VM; the tight loop never releases it.
No FIFO defect, lost EA packet, texture/graphics failure or wrong car resource
is demonstrated as the cause of this first wait.

## N-VM reproduction, coverage and limits

New harness-only files:

* `scripts/prepare-net4d4a-fixture.py`: reuses original bootstrap/dependency
  generator; verifies the executable and creates an ignored fixture/control
  adapter. Existing tests and generated production translations are untouched.
* `experiments/net4d4a/CMakeLists.txt`, `tests/net4d4a_loading.cpp`: isolated
  Node/WASM target linked to the existing unchanged `web-net4d3-v1` core.
* `scripts/run-net4d4a-loading.cjs`: reuses original native Create/Join, actual
  menu parsing, original Ready callbacks and whole `49abd0` Start. Independent
  VMs, original receiver threads and an owned ephemeral N-endpoint test relay.
* `tests/test_net4d4a_loading.py`: source/artifact integrity, exact component
  instruction ranges, unchanged admission and matrix/arrival-control checks.

Actual resources come read-only from `local/web-data-glide3-five-fog-v1`, into
separate MEMFS instances; no real saved configuration/IndexedDB is opened.
Neither roster nor ready flags nor request/ACK values are constructed by the
controller. Timeout/control-process termination ends a blocked experiment; it
is not presented as a native return or cancellation.

**Whole function attempt, N3:** invoking actual `49bab0` after genuine Start
aborts on the existing explicit UI boundary `444be0`, in all three VMs.
It does not reach15. The UI needs a graphical frontend; the subsequent15 UI
pumps include original driver-pointer calls through `9ef938/9ef950/9ef940`
(`44b170`, `.14.cpp:10824`; `4d9120/4d9140`, `.34.cpp:12398/12449`). Node's
component bootstrap has no graphics context. No successful UI return is supplied.
This is a harness limitation, not another failure found in Safari.

**Partial component:** a separately named, non-registered helper executes the
verified original frame setup `49bab0..49bac4` exclusive, complete role/source
loop `49bae3..49bb8b` exclusive, and original epilogue `49bc64..49bc70`.
It preserves the original loops, all car predicates and conditional metadata/
chunk calls, scopes and whole native barrier/send/receiver/callback functions.
Only UI/pumps and later redistribution are outside the component. It is not a
replacement for `sub_49bab0`, whole resource loading or Start-to-race execution.
Original resource scopes retain their two-machine guards; no test policy grants
new resource handoffs.

To reproduce Safari's observed arrival order, HOST enters this component first;
CLIENTS enter only after their **real callback15** is observed. The controller
never publishes a request itself. This explicitly compensates for the omitted
UI interval, not for the network algorithm. A second run enters all components
simultaneously to test the opposite arrival ordering.

| N | Original readiness calls/exits per VM | Source-loop result | HOST pending native responses15 | Resource callbacks15 on CLIENTS |
| --- | --- | --- | ---: | --- |
| 2 | 2/2 | Both complete15 and16; total4/4 per VM | 0 | 1 each |
| 3 | 2/2 | HOST15; both CLIENTS16; totals3/2 and4/3 | 2 × 6 bytes | 1 each |
| 4 | 2/2 | HOST15; all CLIENTS16 | 3 × 6 bytes | 1 each |
| 8 | 2/2 | HOST15; all CLIENTS16 | 7 × 6 bytes | 1 each |

The final matrix is repeated after adding explicit per-link sent/received
byte/hash equality checks. Both matrices reproduce the same outcomes. N>2 HOST
ACK-consumed totals remain the readiness-only `2*(N−1)`; no resource ACK is
published. Depth1/real contenders, frozen HOST clock, original CLIENT15 return,
empty CLIENT queues, original six-byte HOST queues and unchanged readiness grant
counts are asserted. No native timeout/cancel/inactive-peer success path is used.

**Arrival control, N3:** entering CLIENT source loops before request15 yields
HOST15/CLIENT15, with the original six-byte request queued on each CLIENT and
no callback15. It also passes as an explicitly different, earlier starvation
case. The initial runner assumed only Safari ordering and rejected this state;
the retained failed trial was not counted as a successful reproduction. The
final runner records/tests both arrival orders separately. This proves a future
CLIENT source-wait admission must not depend on a request already having been
published. It does not justify modifying the native request/response order.

No metadata/chunk transfer, custom/add-on car, redistribution23+i,31, track load,
race rendering or race performance is validated by this component matrix.
N4/8 refer to the isolated test relay, not the browser relay's current capacity3.
The source loop for i≥2 is statically audited but not reached past the unchanged
N>2 HOST15 policy. No new admission is tested or claimed fixed here. The existing fixed callback
phase catalog in `barrier_admission.h` covers15/16 but not17..22; candidate
validation must add bounded passive coverage for actual higher source indices,
without treating that diagnostic catalog as admission authority.

## Minimal proposed NET-4D4B increment — not implemented

Extend only the **source-owner** resource pair, through a new explicit scoped
context. Keep existing readiness policy and default two-player behavior intact.
Do not enable a range of IDs merely because the PC matches.

| Role | Exact CALL / timeout / ID | Pending instruction | Additional source/peer guard |
| --- | --- | --- | --- |
| HOST | `49bb07`, EAX60, EDX`15+i` | `4a6ab0` | Captured source i in0..N−1; actual peer m=ESI in1..N−1; mapped live peer record, gate clear, ACK[m] still different from expected. |
| CLIENT | `49bb83`, EAX60, EDX`15+i` | `4a6b87` | Same bounded source i; local machine in1..N−1, original live HOST connection; native request still differs from expected, so the original loop genuinely needs callback progress. |

Require all existing protections, independently of the phase number:

1. Valid non-nested explicit caller scope on the bound original main application,
   CPU, thread, TLS and native frame; timeout and source index captured at CALL.
   At wait, `[EBP-4]` must match expected and `[EBP+12]` captured i. Never inspect
   or fabricate an x86 return address. Invalid nested scopes mask outer ones.
2. Genuine native TCP2, Client-Server1, established session3; bounded N2..8,
   unchanged membership, actual HOST/local roles and unique valid machine/player
   mappings. Fail closed if membership, scope or cancellation changes.
3. Per-peer pointer bounds/alignment/liveness and matching original connection
   mapping; distinguish source-owner i from HOST waiting m. ACK already satisfied,
   skipped peer/gate, wrong CALL/role/timeout/index/PC must not grant a handoff.
4. Current VM ownership, the actual bound main entry (`4f7fa0` in browser,
   `600000` only in component tests), recursion depth exactly1, real contenders,
   no active handoff/reentry/termination. Reuse graphics retirement and existing
   FIFO release/readmission; preserve architecture, stack and native cancellation.
5. CLIENT guard must allow the audited wait before callback publication, as the
   arrival control demonstrates. It must never consume/publish/clear a request
   or generate a response on behalf of the original code.

First demonstrate this candidate **in the harness**, including both arrival
orders, all source iterations0..N−1 for N2/3/4/8, actual ACK publish/clear/return
for every peer, wrong-source/peer/role/callsite, membership change, depth and
no-contender controls. No candidate behavior was enabled in NET-4D4A.

The immediately demonstrated Safari need is HOST source i0, peer1 and then peer2.
CLIENT16's current wait is downstream of that HOST stall; these logs do not prove
that request16 was lost or processed. The native loop plus earlier NET-2F evidence
and the new CLIENT15 arrival control justify evaluating the CLIENT source pair
alongside HOST, rather than another single-ID exception. Higher source indices
remain a required candidate test, not accepted behavior.

Do **not** include `49bc3b/49bc5c (23+i)`, `49acea (31)`, scene/input barriers or
runtime lifecycle in this correction. Record the first real successor after the
source loop; resource-file/UI/driver dependencies may expose another limit.
A later Safari preview requires a separate implementation/validation task.

## Commands, completed checks and preservation

```sh
source ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache"
export EM_PORTS="$PWD/local/emscripten-ports"
export PYTHONDONTWRITEBYTECODE=1

local/modern-tools-py313/bin/python scripts/prepare-net4d4a-fixture.py \
  --game build/modern-glide3-game-generation-1080-v1 \
  --binary local/resource-audit-egqtxajs/patch-files/nfs3.exe \
  --output build/net4d4a-loading-fixture-NEW
emcmake cmake -S experiments/net4d4a -B build/net4d4a-loading-NEW -G Ninja \
  -DNET4D4A_CORE="$PWD/build/web-net4d3-v1/libnfs_core.a" \
  -DNET4D4A_FIXTURE="$PWD/build/net4d4a-loading-fixture-NEW"
cmake --build build/net4d4a-loading-NEW -j 2
for n in 2 3 4 8; do
  node scripts/run-net4d4a-loading.cjs \
    build/net4d4a-loading-NEW/net4d4a_loading.js \
    build/net4d4a-loading-fixture-NEW local/web-data-glide3-five-fog-v1 \
    "local/net4d4a-component-N${n}-NEW" "$n" C 1 component request-first
done
# Additional controls: same runner, new output directory, N3, C 1 whole;
# and N3, C 1 component simultaneous. No live relay is modified.
```

Final artifacts: `build/net4d4a-loading-fixture-v3`, `build/net4d4a-loading-v3`;
final matrix: `local/net4d4a-review-v1/final-component-N{2,3,4,8}`.
The five Python harness-integrity checks and six existing NET-4D3 profile tests
pass. Compilation/linking use warnings-as-errors; the existing SDK advisory for
pthread+memory-growth remains. Early test-only compile attempts exposed a helper
namespace qualification and unused-label issue; both are corrected in the
fixture adapter, not by suppressing diagnostics or editing generated C++.

The114 protected artifacts, both later NET-4D3 previews, eight foreign files and
all877 pre-existing nonignored source/doc/test files retain their hashes.
No saves/reference resources are modified. No production compilation or GPU
suite is repeated: production/core/policies are byte-identical, and no graphical
contract is changed. Node component behavior does not validate a game frame or
Safari progress beyond Loading.

**Next action:** review/authorize the narrowly scoped NET-4D4B source-owner
admission above. No additional generic Safari reproduction is needed to establish
this first cause. Full Loading and later barriers remain explicitly unvalidated.
