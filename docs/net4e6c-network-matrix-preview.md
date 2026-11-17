# NET-4E6C — Complete network gate and CLIENT1 experimental preview

## Decision and exact preview

**All current gates pass. One experimental CLIENT1 game preview is published
under the explicit NET-4E6C authorization.** The historical intermittent Ready
failure remains unexplained. No readiness workaround or admission change was
made, and **complete Continue is not validated by this harness**.

Build: `nfs3-net4e6-client1-preview-20261114T212558Z`.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e6-client1-preview-20261114T212558Z/nfs3hp.html>

Use this same URL in all three Safari instances, **without `netRole`**.
Transport remains `ws://127.0.0.1:8004/net1`; roles follow native Create/Join.
Storage is private temporary MEMFS: no user IndexedDB mount, migration, import,
save write or fabricated config. Reload discards this preview's temporary data.

This is the first staging of the previously compiled, unserved NET-4E6 candidate.
Its incremental game/API build and link dependencies are current; no work was
required. The original compiled identifier is retained, rather than relabeling
old bytes as a new compilation. No old preview or main URL is replaced.
Fresh guard and GPU harness compilations are separate test artifacts.

References: [NET-4E6](net4e6-client1-continue-admission.md),
[NET-4E6A](net4e6a-ready-bootstrap-audit.md),
[NET-4E6B](net4e6b-ready-causal-capture.md),
[preview procedure NET-4E4](net4e4-host9-continue-admission.md).
Private evidence: `local/net4e6c-review-v1/`; no private logs are staged.

## Original network matrix: all33 cases executed once

The exact original runners, binaries, fixtures, order, N, A/B/C modes,
two-repeat paired cases and automatic-role NET-3A case are retained. No case
was skipped or replaced by a diagnostic binary. `network/plan.json` records
every command, profile/scenario/N, JS/WASM/fixture hashes and native Ready
address provenance before the first case. `network/results.json` records every
exit code. Each case has raw controller stdout/stderr, original child logs and
relay/wire results, plus a separate passive trace directory.

| Original index | Profile / scenario | N | Result |
| --- | --- | --- | --- |
|1–3|NET-4D2B baseline A/B/C|2|3/3, exit0|
|4–6|NET-4D2B baseline A/B/C|3|3/3, exit0|
|7–9|NET-4D2B baseline A/B/C|4|3/3, exit0|
|10–12|NET-4D2B baseline A/B/C|8|3/3, exit0|
|13–15|NET-4D3 readiness A/B/C|2|3/3, exit0|
|16–18|NET-4D3 readiness A/B/C|3|3/3, exit0|
|19–21|NET-4D3 readiness A/B/C|4|3/3, exit0|
|22–24|NET-4D3 readiness A/B/C|8|3/3, exit0|
|25|Legacy paired H|2|Pass, exit0|
|26|Legacy paired I|2|Pass, exit0|
|27|Legacy paired J / Runtime8 control|2|Pass, exit0|
|28|Legacy paired K / Runtime8 admission|2|Pass, exit0|
|29|Legacy paired L / Continue control|2|Pass, exit0|
|30|Legacy paired M / Continue admission|2|Pass, exit0|
|31|Legacy paired R / Finish7|2|Pass, exit0|
|32|Legacy paired S / Summary33|2|Pass, exit0|
|33|NET-3A candidate, automatic roles|2|Pass, exit0|

These are **33 successful test assertions**, including controls that deliberately
observe native retention under insufficient admission before the existing test
controller proceeds. They do not mean33 complete Loading/game/race executions.
Legacy Runtime8/Continue components retain their documented controlled fixture
preparation; they are not a replay of the loaded-world pause UI. No new native
state, message, Ready or ACK was created by this increment.

The runner stops on any nonzero case and preserves it as `first-failure.json`.
No such failure occurred here and no functional case was rerun. The prior
NET-4E6 case9 failure and historical NET-4D5B failures remain unchanged, not
overwritten or reclassified as successes.

### Ready coverage without replacing original WASM

`experiments/net4e6c/ready_trace.cjs` reuses NET-4E6B's passive SDK markers and
the unchanged NET-4D5B setter/event observer. The generated JS is instrumented
in memory only. Handler construction, order, callbacks, argument passing,
native call count and results are preserved. No native policy or WASM byte is
modified. Each executable is pinned by hashes.

The24 N-VM cases use the actual SDK callback. The nine paired cases use their
existing `net2h_receive` export; the existing export wrapper is observed before
and after that original call, forwarding its result unchanged. No callback or
export is invoked by the diagnostic. These are distinct real transport paths,
not a claim that all harnesses use the SDK callback.

The runner disassembles each unchanged WASM to identify its actual Ready store,
verifies the original receive/startup path and revision layout, and reads the
native ready/dead/revision fields after the real callback/export returns.
These are **unlocked observations**, not coherent transport-mutex snapshots.
They supplement, rather than replace, the original post-receive C++ op8 audits,
successful WSAStartup audits and actual harness-consumer milestones.

`network/ready-coverage.json` and the correlator establish:

- 174 actual guest processes and378 actual Ready arrivals.
- All378 arrivals have an installed handler, a corresponding real native call
  and a post-return sample ready1/dead0. In SDK cases, the original C++ op8 and
  WSAStartup audits also match the wire totals, and `NET4D1-READY` is observed
  for every endpoint. Paired cases reach their original transport/native socket
  and barrier preparation milestones.
- All Ready boundaries fit inside the bounded traces. The JS buffers discard
  4389 **later traffic** marker attempts; the correlator checks every Ready
  against wire evidence, so those caps do not hide missing Ready coverage.
- PID, case, WebSocket object, local sequence and monotonic local times are
  retained. No cross-process ordering or native machine identity is inferred
  from filename suffixes, endpoint launch order or local clock origins.

This is positive publication/consumer evidence from the original binaries,
not NET-4E6B's fresh C++ diagnostic build substituted into the matrix. It does
not expose every internal guard outcome in a failing original callback, and
**does not explain the historical intermittence**. Current publication relies
on this task's explicit green-gate authorization, not a causal Ready fix or the
old NET-4D5B publication exception.

## Additional regressions and exact scope

| Gate | Current result | Scope / limit |
| --- | --- | --- |
| Game/API CPU/WASM build and link dependency check |Pass|Existing separate `web-net4e6-v1`; incremental build reports no work. No stable build is rebuilt.|
| Fresh CLIENT1 guard harness compile/link |Pass|Separate ignored output, original source, installed SDK.|
| CLIENT1 guards/provenance models |527 checks pass|Positive/negative caller, role, N, phase, pending, context/predecessor/subsets, stale identity/epoch and11 rejection dimensions. No native Continue or guest writes.|
| E6 / E4 / E2B / D5B profile tests |5/5 +5/5 +4/4 +4/4|Reversibility, native bytes/contracts, source preservation, opt-in/N=2 delegation, bounds; D5B includes inspection of retained72 historical results.|
| Current CPU/WASM APIs |13/13|FIFO/VM, pause input, Glide3 ownership/threads, NET1, roles/lobby, textures, Fog, video, config, protection/range validation and Modern ABI/API.|
| JS transport/launcher/storage/Download |11/11|Existing tests; synthetic/isolated storage only, no user database access.|
| Current-layer native components |24/24|Six independent components ×N2/3/4/8, client-first arrival. Original callbacks/ACKs and native returns; not contiguous graphical Loading.|
| Retained Runtime8 guard executable |556 checks pass|Scalar/synthetic contract facts only; no new native N>2 Runtime8 execution.|
| Retained HOST9 guard executable |430 checks pass|Positive/negative scalar guards; no new native N>2 HOST9 execution.|
| Fresh GPU harness compile/link |Pass|Links the actual current `web-net4e6-v1/libnfs_core.a`, not an older core.|
| Real Safari GPU probes |7/7|contracts, driver, fixture, pattern, video modes, serialized state, draw-sampling-contract.|
| Native preload resources |3/3 exact|Actual offsets/lengths/hashes in the compiled data package.|
| HTTP |5/5 full artifacts + manifest|Complete streamed size/SHA equality for HTML/JS/WASM/data/symbols; manifest coherence; native resources are inside that verified data package.|
| Real single Safari startup |Pass|Start only, actual driver binding/context and introduction progress; no multiplayer, menu navigation or race.|

The24 current-layer components are `source` (15+machine), `redistribute`
(23+machine), `done`31, `scene`13, `config`3/4 and `input`5/6. All use the
current E6 fallback build/fixture. `component-coverage.json` checks E6
calls/exits/handoffs remain0 across their pre/post component snapshots, including
N=2. This validates no intervention outside CLIENT1, not execution of CLIENT1
in a complete paused world. Other arrival orders remain covered by unchanged
historical component evidence, not claimed as newly executed here.

A test **invocation error** was retained separately: the first checks script
called `cmake --build` on the old guard directory, which contains a directly
compiled executable and no CMakeCache. No guard test or compiler ran in that
invocation. The corrected command compiled the same guard source directly to
a new ignored directory; its first actual test execution passed527 checks.
`checks.json`, `failed-check.json`, compile logs and `checks-final.json` retain
both events. This is not a failed functional regression replaced by a rerun.

The GPU probe is separately staged as
`nfs-glide3-net4e6c-regression-20261114-v1`, with current-core provenance.
It traverses real translated THRASH for its driver/pattern cases and retains
RGB565/ARGB1555/ARGB4444, alpha/depth/occlusion, Fog/passes, lines, LFB/finish,
textures/resources, video transitions and serialized-state tests. The
draw-sampling contract reports **entireRGBAEqual=1** and exact non-timing
counter/state/resource equality, including transparency, Fog, mirror and
LFB/finish cases. It is a synthetic contract comparison, not Windows pixel
parity or an N-player Continue/handoff image comparison. No performance claim
or renderer optimization is made.

## Preview resources, HTTP and real Safari startup

The compiled native package contains:

| Resource | Bytes | SHA-256 |
| --- | ---: | --- |
| `drivers/nglide/voodoo2a.dll` |69120|`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`|
| `drivers/nglide/glide3x.dll` |1425408|`87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6`|
| `drivers/nglide/thrash.ini` |166|`e2c4e128a3c9dd7fb6cddf10a83e29613f70c392e8b938eac0577a66ff98022c`|

Packaging the historical wrapper does not translate or execute nGlide. The
real startup binds THRASH to the implemented Glide3 backend. The staged
manifest records E6's CLIENT1 profile, unchanged HOST1 and the E4/E2B/D5B
dependencies. Static/runtime traces for Runtime8, HOST9, CLIENT1 and phase1
remain in the playable binary; the matrix-only Ready preload is not shipped.

Observed in the owned Safari startup:

- 01:28:46.927 UTC: real MEMFS directories, no fabricated config, no IndexedDB
  mounted.
- 01:28:46.973: `drivers\\nglide\\voodoo2a.dll` bound to
  `modern_glide3_thrash.dll`.
- 01:28:46.974: actual CLIENT1 and HOST9 experimental banners.
- 01:28:47.025: actual context attributes include `alpha:false`.
- Original MAD decoding/LFB presentation progresses; framesPresented reaches378
  in the final observed snapshot. Status is `Running — temporary session`.

The native introduction uses640×480 here; that is not a multiplayer race
resolution test. No fatal WASM/driver binding error or relay startup timeout is
observed. Only Start was clicked; the owned session was closed after observation.
No menu choice, race, pause or Continue was automated.

## One pending three-Safari acceptance

1. Open the exact game URL above in three Safari instances, without `netRole`.
   Use native TCP/IP Client-Server: one Create Game and two Join Game,
   host address `10.0.0.1`, relay8004.
2. Enter the race. Press Esc on HOST; verify pause in all three.
3. Select Continue and check whether all three return to racing.
4. If successful, repeat Esc→Continue once.
5. Download **all three complete logs before reloading**, even if blocked.
   Retain the full build-prefixed browser-log files; native machine/role fields,
   not download suffixes, determine identity. No marker or console is required.

Required evidence remains original CLIENT9 consume/reply/return and reset,
CLIENT1 predecessor validation, actual handoffs, callback/request1 publication,
consumption/reply/return, then HOST ACK1 publication/consumption and native
continuation. All three must clear pause and advance clocks/world/presentation
after both Continue attempts. If CLIENT1 returns but HOST1 stalls, preserve the
new PC/state/VM/transport evidence for a separate audit. Do not widen HOST1 or
any other policy on the basis of these test successes.

## Changes, preservation and reproducibility

New test/report files only:

- `experiments/net4e6c/ready_trace.cjs`.
- `scripts/run-net4e6c-matrix.py`, `scripts/analyze-net4e6c-matrix.py`.
- This report.

No pre-existing production, admission, callback, renderer, physics, clock,
FIFO, persistence or test source is modified. The114 protected artifacts,
eight unrelated files, all978 pre-existing nonignored files, checked D3/D4B
previews and10 additional E2B/E4 artifacts have zero hash mismatches.
The principal URL and saved data are untouched. The HTTP manifest also matches
the staged bytes exactly and confirms temporary MEMFS, relay8004 and CLIENT1.
The new preview/GPU probe and all private logs remain ignored artifacts.
No cleanup, staging to Git, commit or push occurs; branch remains `port-web`,
HEAD `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`.

Primary commands/evidence:

```sh
source ../emsdk/emsdk_env.sh
export PYTHONDONTWRITEBYTECODE=1
local/modern-tools-py313/bin/python scripts/run-net4e6c-matrix.py local/net4e6c-review-v1/network
local/modern-tools-py313/bin/python scripts/analyze-net4e6c-matrix.py local/net4e6c-review-v1/network
# The output directory above already exists: use a NEW directory to reproduce.
```

`run-checks-final.py`, `run-loading.py`, `run-gpu.py` and
`run-http-startup.py` are retained under the private review directory with their
commands and result JSON/logs. `gpu-full-results.json`, `native-resources.json`,
`http-artifacts.json`, `startup-state.json` and preservation checks record the
actual scope. New source code has not been introduced to make a failing test
pass, and the historical Ready cause and full Continue acceptance stay open.
