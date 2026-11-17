# NET-4E2B — Experimental Runtime8 admission and temporary Safari witnesses

## Status

**Experimental preview ready; three-player pause is not validated.** The user
explicitly changed the validation method after NET-4E2A: do not rebuild the
headless world's graphics initialization to reach Runtime8. The NET-4E1 Safari
evidence and original executable establish the wait; automated checks below
cover contracts, unchanged policies, reachable native components and graphics
regressions. They do not demonstrate native Runtime8 completion for N>2.

Build: `nfs3-net4e2b-runtime8-preview-20261114T132652Z`.

URL:
<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e2b-runtime8-preview-20261114T132652Z/nfs3hp.html>

Relay: `ws://127.0.0.1:8004/net1`, existing experimental three-endpoint profile.
All three instances use the **same URL without `netRole`**. Storage is private
temporary MEMFS, no IndexedDB mount/import/migration; reload discards the session.

References: [NET-4E1](net4e1-n-player-pause-audit.md),
[NET-4E2](net4e2-runtime8-vm-admission.md),
[NET-4E2A](net4e2a-native-runtime8-bootstrap.md),
[NET-4D5B](net4d5b-loading-vm-admission.md).

## Exact admission contract

The only new caller is original `4c56c7 → sub_4a6a10(30,8)` in the pinned Modern
executable (SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`).
Its instructions/arguments and the input-target stores were verified in
NET-4E1/2/2A. No new native code, return address, packet or ACK is manufactured.

| Guard | Required condition |
| --- | --- |
| Explicit caller | Generator-created `net4e2b::Scope` at `4c56c7`; timeout30, phase8, nonzero native ECX input target. No x86 return-address inspection. |
| Profile/count | Opt-in `NFS_NET4E2B_RUNTIME8=ON`, verified separate overlay on NET-4D5B. Experimental predicate accepts native machine counts3..8; this preview's relay supports three endpoints. N=2 delegates unchanged. |
| Context | Same application, CPU object, FS, SDL owner thread and calculated original barrier frame; no nested/handing-off scope, no runtime termination. Same readiness-bound main thread/application/FS. |
| Native role/PC | HOST only at `4a6ab0`; CLIENT only at `4a6b87`. Frozen native membership must still match and have valid unique machine slots. |
| Session | Native TCP provider2, EA session3, Client-Server topology1, native cancellation0; original main mode excludes0/1, signed submode <=1. |
| Native order | Frame phase8 and saved target match the caller. `7d36c0 !=0`, `7d36c8 == target`, `7d36cc == target`, `560108 ==1`; signed consumed input cursor >=target. The cooldown is not re-evaluated after the native caller has published the target. |
| HOST peer/connection | Actual ESI in1..N−1. Original peer pointers must be unique, aligned live108-byte records, with exactly N−1 live records. No fixed peer1 assumption. |
| CLIENT connection | Original HOST connection record remains live. |
| Pending | HOST gate for actual ESI is0 and its ACK is not8; CLIENT request word is not8. A callback that entered but has not published request8 is eligible. Already satisfied/gated waits do not yield. |
| VM | Current thread actually owns the VM, original main entry matches, recursive depth exactly1 and real queued contenders exist. Metadata sampling is nonblocking. |

The handoff is **the same** `net1::barriers::detail::handoff` used by the existing
policies: graphics retirement through `unlockContext`, controlled release and
FIFO readmission through `lockContext`. No mutex algorithm, clock, sleep,
presentation rate, physics or protocol change is introduced. Architectural CPU
state and seven original stack words are copied before handoff and asserted
unchanged afterwards, allowing the existing runtime termination publication.

The new scope embeds the original typed Runtime8 `BarrierCallScope`. For N=2,
admission delegates through unchanged NET-4D5B/D4B/readiness/stable policies.
Outside the Runtime8 scope the same delegation applies. Continue9/1, Finish,
other runtime calls and all ten NET-4D5B callsites gain **no** new admission.

## Reproducible implementation

Production integration points changed:

- `CMakeLists.txt`: default-OFF option, prerequisite/overlay verification and
  compile definition only for the explicit NET-4 profile.
- `cmake/Web.cmake`: experimental notice; temporary storage and automatic roles
  remain inherited.
- `experiments/net1/guest.cpp`: opt-in include, diagnostic snapshot composition
  and experimental banner; existing VM handoff implementation is unchanged.
- `scripts/stage-glide3-game-preview.py`: records/verifies E2B provenance.

New files:

- `experiments/net4e2b/admission.h`: one-caller guarded admission.
- `experiments/net4e2b/trace.h`, `observe.h`: **temporary**, concentrated witnesses.
- `scripts/prepare-net4e2b-profile.py`: isolated reproducible overlay on D5B;
  generated C++ is never edited manually. Native instruction comments/bytes are
  unchanged and the complete overlay is mechanically reversible.
- `tests/net4e2b_guards.cpp`, `tests/test_net4e2b_profile.py`: contract models,
  rejection controls, overlay provenance and preservation checks.
- `experiments/net4e2b/CMakeLists.txt`, `tests/net4e2b_loading.cpp`,
  `scripts/prepare-net4e2b-fixture.py`, `scripts/run-net4e2b-loading.cjs`:
  reuse the existing native component fixture to test the new layer's fallback.
  No additional world or graphics bootstrap is constructed.
- This report.

Generated game overlay: `build/net4e2b-runtime8-profile-v5`.
Game build: `build/web-net4e2b-v1`.
All earlier policies and their source files remain byte-identical.

## Temporary trace format

Prefix: `[NET-4E2B]`. The install banner is text; event records are JSON schema1.
Each record includes build, local monotonically increasing sequence, monotonic
measurement time, native HOST flag, native machine number/count, slots/peer
mapping, PC, phase, peer/connection, guest thread/FS, host thread, sampled VM
owner/entry/depth/contenders/current hold duration, registers and coordination
state. `vmSampled=false` must not be interpreted as owner0. `holdMs` samples
must not be summed as exclusive elapsed time.

Important namespaces and limitations:

- `connection` is the **native EA connection-record address**, not a WebSocket
  stream ID, socket number, GL object or player name. HOST peer mapping identifies
  its native machine. Existing transport snapshots provide socket/stream data.
- `callbacks8` means **EA type4 / barrier8**, not EA control tag8 or relay Ready8.
- `EA-request-consumed` means consuming the native request word; it does not mean
  `recv` has removed the raw TCP frame. The original receiver consumes a frame
  after its callback, as demonstrated in NET-4E1.
- Entry registers are the actual `(30,8,target)` caller values. Later register
  samples describe their own PC; they must not be read as fresh call arguments.
- `nativeClock` is the original128Hz clock at`79c1a4`; `target`,
  `consumedInput` and the published pause cursor are native input cursors.
  None is a new wall-time/simulation-speed measurement.
- Local sequences and clocks order each endpoint's events. They are not a
  calibrated clock shared by three Safari instances; correlate roles, native
  machines, phases, targets and connection/message evidence across logs.

Observed event classes:

| Event | Meaning |
| --- | --- |
| `Runtime8-enter`, `Runtime8-scope-exit` | Actual authenticated caller scope; exit alone is not proof of successful ACK processing. |
| `Runtime8-pending`, named guard rejection | First eligible peer wait / first rejection reason in that scope, with native PC/state. |
| `VM-release-request`, `VM-reacquired` | Before requesting the existing handoff and after a positive handoff. A request alone does not prove VM was released. |
| `EA-type4-callback-enter/exit` | Original callback entry and final RET instruction; records the original source and phase, including pre-scope request8 arrival. |
| `EA-ACK-published`, `EA-request-published` | Immediately after the original native publication instruction. |
| `EA-ACK-consumed`, `EA-request-consumed` | Immediately after original native clearing, with peer attribution. |
| `EA-original-reply-send-call` | Original reply CALL at `4a6c33`, not an invented send or a claim that the CALL returned. |
| `EA-barrier-epilogue` | Reached `4a6c38`, after the original reply/peer loop; final scope exit is separate. |
| `native-pause-activated` | Original pause store has executed at `4c4dbe`; sampled at `4c4dc4`. Menu visibility still requires Safari. |
| `Continue-native-call/return` | Four existing Continue9/1 callers and their following PCs, observation only. |
| `native-resume-flags-cleared`, `native-world-after-resume` | Original resume flags cleared, then first following original world update. |
| `native-timeout-inactive-or-cancel` | Original exceptional branches; distinguish by PC and cancellation field, not the label alone. Existing relay/transport logs retain disconnect/error details. |

The observers do not dump every frame, draw, packet or wait iteration. Console
printing is capped at96 events; the recent ring is capped at192. Releases are
traced only twice per peer per scope, guard reasons once per scope, and world
updates only once after a native resume. Exact aggregate handoff/call/callback
and per-peer ACK counters remain available after console suppression. They are
cumulative per application, not one-ACK-for-an-entire-session assertions.

The existing periodic/download snapshot now contains `net4e2b` with sequence,
drop count, call/exits/handoffs, rejection counters, callbacks/requests/replies,
per-peer ACK publication/consumption and recent events. Snapshots are asynchronous
aggregates; event ordering and native milestones provide transition evidence.
`drops` explicitly marks lost trace publications. The recorder reuses the
existing D5B publication mutex with **try-lock only**; no new periodic timer,
native synchronization mechanism or guest-memory access during Download is added.
Original tag8 target coordination is represented by native target/pending fields;
there is no new raw tag8 packet dump. Do not remove these temporary witnesses
before three-Safari validation.

## Verification results and evidence boundary

Private detailed evidence: `local/net4e2b-review-v1/`.

| Check | Result | Actual scope |
| --- | --- | --- |
| Game CPU/WASM compilation/link | Pass | New opt-in game/profile and current shared core. |
| Guard contracts |556 checks pass| Synthetic scalar/order/role/membership facts and11 rejection projections. No fabricated state is written into a guest VM; this is not native Runtime8 execution. |
| Overlay/preservation Python tests |4/4 pass| Exact reversal, identical native instruction encodings, current verified manifest, prior policy/graphics hashes and bounded diagnostics. |
| NET-4D5B Python regressions |4/4 pass| Includes checking existing72 native component results; those72 historical executions were **not rerun** here. |
| E2B fallback native components |N=2,3,4,8 pass| Freshly compiled E2B layer; client-first original input5/6 completes with unique native ACKs and zero E2B calls/exits/handoffs. This validates delegation, not Runtime8. |
| Network/readiness/legacy pause |33/33 pass| Fresh runs of existing N=2..8 readiness controls and NET-2H/I/J/K/L/M/R/S/NET-3A paired regressions, stopped on any unexpected failure. |
| CPU/WASM API tests |13/13 pass| VM admission/FIFO, pause input, Glide3 threads, NET1, roles/lobby, textures/fog/video/config, memory protection/ranges and Modern APIs. Newly compiled test binaries. |
| JS/transport/launcher/storage/download |11/11 pass| Includes three-endpoint routing, temporary/persistent separation, large/failing-summary downloads and preferences. Synthetic namespaces only. |
| Safari GPU probes |7/7 pass| Contracts, driver initialization, fixture, normal pattern, video modes, serialized state and Draw-sampling contract. |
| GPU image/state equivalence |Pass within synthetic tests| Exact complete RGBA equality, counters/state/resource invariants, transparency/depth/occlusion/fog/mirror, replacement/LFB/finish in the existing Draw-sampling contract. No claim of N-player pause-image equivalence. |
| HTTP artifacts |5/5 exact hashes and sizes| HTML, JS, WASM, data and symbols served200 from the new folder. |
| Real single Safari startup |Pass, observed about25 seconds after Start| Own session only, no menu navigation, Escape, lobby creation or race. |

GPU details include normal29-sample THRASH oracle, fog67 samples, ARGB4444's42
samples, line19 samples, LFB read/write/lifetime/finish and
`640→720→1080→720→640` native mode tests. Renderer, alpha=false, batching,
Dispatch/Draw sampling, precision and five Fog levels are unchanged. These
synthetic checks do not close unrelated visual fidelity findings.

The actual startup bound verified `drivers\nglide\voodoo2a.dll` to
`modern_glide3_thrash.dll`, completed DllMain PROCESS_ATTACH, entered real NFS,
initialized Glide3 and created the SDL context with `alpha=false`. The original
MAD/LFB path progressed to reported `framesPresented=379` in the observed intro;
that is a native counter, not a measurement of379 unique visible GPU frames.
No fatal startup error occurred. No automatic menu or multiplayer pause was
claimed as validated. The existing SDK `mprotect` diagnostic remains a documented
limitation, not a new success implementation.

The packed resource bytes were inspected using the packager offsets:

- `drivers/nglide/voodoo2a.dll`:69120 bytes, SHA-256
  `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
- `drivers/nglide/glide3x.dll`:1425408 bytes, unchanged reference resource.
- `drivers/nglide/thrash.ini`:166 bytes, unchanged reference resource.

Runtime8 remains unreachable through the current graphical-bootstrap-limited
Node component fixture. No test above is presented as a successful N>2 Runtime8
request/callback/ACK/return/pause sequence. Actual N>2 memory guard observations,
Runtime8 handoffs, post-barrier native work and Continue remain for Safari.
Historical Ready intermittence did not recur in these regressions; its cause
remains unexplained and is not declared fixed.

## Three-Safari manual acceptance

1. End previous multiplayer test sessions, then open the exact URL above in
   three Safari instances. Press Start and use the original intro/menu controls.
2. Use TCP/IP Client-Server. One instance creates the game; two join at
   `10.0.0.1`. Do not add `netRole`. The original engine assigns native identities.
3. Start a race and confirm all three enter the world.
4. Press Escape **once on HOST**. Observe each instance. Native flag evidence
   alone does not prove a usable menu; report which menus actually appear.
5. If all three reach pause, try original Continue and observe each endpoint.
   Continue9/1 has deliberately not gained N>2 admission; record any next wait.
6. Before reloading/closing, click **Download log in each launcher**, including
   frozen instances. Supply all three complete files, not tail extracts. They
   share the build-name prefix; Safari may add suffixes. Role/machine fields,
   not suffixes, will identify the instances. No console commands or markers.

Acceptance requires original per-peer request/ACK publication and consumption,
Runtime8 epilogues/scope exits, native pause activation and actual observed menus
on all three. A positive Continue result additionally requires original9/1
coordination and resumed world/clock/presentation evidence. Passing Runtime8 or
a guard model does not establish either result in advance.

## Preservation

The four shared integration files above changed only for this default-OFF
profile. Existing admission headers, VM/FIFO implementation, protocol/relay,
physics, clocks, graphics and storage behavior remain unchanged. All pre-existing
pending work is retained. Main URL, earlier previews, stable artifacts, saves,
114 protected artifacts and eight unrelated files are preserved and checked.
No cleanup, commit or push is performed. Temporary traces stay enabled in this
preview until a later explicitly validated removal step.

Final fingerprint audit: of931 pre-existing non-ignored files, only the four
authorized shared integration files listed above changed. All114 protected
artifacts, eight unrelated files, extra D3/D4B previews and the five served
NET-4D5B artifacts match their retained hashes. `git diff --check` passes.
Earlier pending modifications, including the relay and game-preview changes
from NET-4, remain intact. The working tree is deliberately not clean; no files
were staged or published to Git.
