# Native visibility limits and automatic diagnosis

**Deferred:** the user now confirms Full resolves their tested geometry symptoms,
with one residual sign onset. No all-track/culling claim is made. Keep this
inventory; do not extend visibility diagnostics or distances in the Fog task.

The initial twelve-report candidate below is historical. The user reports
remaining bridge onset, a hillside gap and side-geometry changes. Their supplied
log ends its native reports before that segment, so it cannot establish the
late effective setting. The active [bridge follow-up](bridge-geometry-diagnostics.md)
adds continuing aggregates, recent-window download and separate menu/storage/
applied-state diagnostics. No gap cause or visibility correction is claimed.

## Result and scope

The reported distant-tree/object onset is **not yet attributed to a particular
native rejection or LOD transition**. The earlier supplied texture-diagnostic
log records View Distance index **2**, which the actual English resource maps to
**Medium**. It also records Horizon/Car Detail index 0, which map to High, not
Low. This is evidence about that earlier snapshot, not an assertion that the
user has kept every setting unchanged since then.

The original engine already offers **Full** and **Far**. No custom distance
extension is justified before checking the effective native setting and actual
decision counts. This candidate retains Original engine behavior, adds automatic
bounded read-only telemetry, and leaves the user's saved settings untouched.
It does not strengthen fog, change physics/collision/AI activation, alter timers,
optimize FPS or increase resolution. The rock investigation is explicitly deferred.
Manual Mark phase no longer arms its dormant wall capture; no marker is required.

## Verified controls and effective ranges

The pinned Modern PE menu binding `viewlevel` at 0x556730 points to 0x6fbc28 and
label list 0x556252. Its ushort text IDs resolve through the offset table in
`fedata/text/text.eng`. Horizon (`hrzlevel`) independently points to 0x6fbc2c;
Car Detail to 0x6fbc1c and Special Effects to 0x6fbc30. No resource bytes are
modified or added to Git. `audit-object-texture-flow.py` now records these
verified labels with the native range table in an ignored report.

The following are **main-view, daytime, ordinary-mode** values. The native
setup has separate night/mode offsets and mirror selection, so an ordinal is
not enough to infer every active pass. Values are native units, not verified meters.

| View Distance | Index | Block distance cutoff, view +0x34 | LOD near threshold, +0x40 | LOD far threshold, +0x44 | Other range, +0x30 |
| --- | --- | --- | --- | --- | --- |
| Full | 0 | 500 | 500 | 500 | 500 |
| Far | 1 | 500 | 110 | 150 | 500 |
| Medium | 2 | 275 | 61 | 83 | 500 |
| Close | 3 | 200 | 44 | 60 | 500 |

`sub_41d620` selects the table at 0x41d6e4 and converts its 16.16 view fields to
floating point. `sub_41aa60` chooses far LOD **0** above the far threshold,
middle **1** between thresholds, and near **2** at/below the near threshold.
Equality stays in the nearer class. Full therefore keeps the near class through
its 500-unit block range in this main-view profile. It is not unlimited distance.
Far increases the block range without Full's all-near LOD selection.

The isolated probe translates and executes the **actual pinned native instructions**
for these two functions against synthetic memory. It verifies 48 combinations
of distance/night/mode/mirror and 60 actual LOD boundary cases, including mirror
table offsets. No game loop, startup, physics, resource loader, renderer or race
is executed by that probe.

Horizon High/Low/Off affects separate horizon/background and mirror-related
paths (including 0x47a8fe / sub_47b380); it is not a synonym for Full distance.
Car Detail High/Medium/Low selects vehicle/model behavior independently.
Special Effects has its own object consumers. None of these labels proves that
every tree uses the block-LOD path. The game can already improve visibility via
View Distance; the candidate does not select that option automatically.

## Actual flow and consumers

- Static verified direct callers: `sub_41b9b0` calls `sub_41cdc0` at 0x41babd;
  `sub_41cdc0` calls `sub_41aa60` at 0x41ce9b. Native range setup is called from
  sub_41aaf0, the shared sub_41d814/sub_41d870 code at 0x41d894, and sub_41d960.
  These are not an assumption that a function name means visibility.
- The FRD loader reads the last block index into 0x5dd83c and initializes block
  structures. Hometown's last index 119 describes 120 records. Browser preload,
  decoded CPU geometry and atlas residency are three different stages.
- `sub_41cdc0` iterates the current native candidate list. A signed **-1** entry
  is excluded before any distance test. A list/reference-block change can change
  eligibility without a texture upload or draw-distance rejection. This is
  distinct from a resource not loaded, and is not interpreted as AI activation.
- A candidate uses a 0x5c0-byte block stride from 0x571370. At **0x41ce6a**,
  squared X/Z separation is compared with the current view's +0x34 range squared;
  the actual CF consumed by the branch determines distance rejection.
- The **0x41ce85** branch consumes the result of `sub_41bf30`, a geometric
  bound/clipping test. Only survivors reach the discrete LOD result at 0x41ceb5,
  including native forced-LOD and mirror adjustments.
- The later **0x41cf47** rejection is **not another far-plane test**.
  `sub_4bbde0` reserves aligned temporary geometry space using 0x55fe34/0x55fe38
  and capacity 0x7a3d04; a failure returns zero. Telemetry labels it bufferReject
  and records the actual head/base/capacity snapshot separately from culling.
- Individual-object paths can still clear a submission flag, for example near
  0x4cbde9 in sub_4cbc90. This candidate does not assume those thresholds belong
  to every observed tree. If block routes remain accepted at the reported onset,
  the next targeted probe is that object's submission/LOD path.

The Glide bridge receives already projected vertices. Its orthographic clip/depth
range 0..65535 is **projected depth**, not a 65535-unit world view distance.
Increasing the canvas, GL viewport, fog or that orthographic range cannot recover
geometry already rejected above. View fields +0x2c/+0x30 are recorded without
claiming a complete world near/far-plane contract. A specific object's projection
clipping remains a possible downstream cause, not a measured explanation yet.

## Capacity review before any future extension

No capacities are increased in this task. The native 0x5c0 block records start
at 0x571370; 300 such records reach 0x5dd070, the next native global area.
Hometown's 120 records fit that existing layout. This arithmetic is not permission
to load arbitrary larger tracks or overrun the original loader.

The native FRD allocation helper has a **0x310000 (3,211,264-byte)** budget;
telemetry records current usage. Temporary geometry has a separate live capacity
at 0x7a3d04, now also recorded; it is not assumed equal to the FRD budget.
The host renderer still stages 32,000 vertices and has its existing atlas,
descriptor/token and format limits. No extra GPU residency follows just from
finding all files in MEMFS.

Full is already a native option and updates range plus LOD coherently. Compared
with Medium, its main-view cutoff radius is 500/275; an ideal uniform planar
distribution could admit roughly 3.31 times the area. That is geometry arithmetic,
**not an FPS forecast**: track layout, candidate lists, frustum and assets matter.
Full also retains higher detail farther away, increasing CPU work and temporary/
vertex pressure. It has not been stress-validated on every track/view here.
Anything beyond native Full requires demonstrated benefit and measured headroom
in those distinct limits before a configurable Original/extended pair is added.
There is no new port selector or duplicated saved preference in this candidate.

## Automatic diagnostics and source changes

`disasm/visibility.py` pins eight exact instruction boundaries against the PE.
The generator emits observer calls **before the original instructions**, guarded
by `NFS_WEB_VISIBILITY_TRACE`. That option defaults OFF; it is ON only in this
diagnostic candidate. Generated C++ is never edited manually. The selected fresh
translation is in `build/modern-visibility-v2/disassembly_modern`; the earlier
translations and executable artifacts are preserved. Generation still reports
the same 60 unsupported CRT sites and retains their fatal diagnostics.

`src/nfs3hp/web_visibility.h/.cpp` observes const CPU state and guest memory.
Automatic reports every three diagnostic seconds aggregate each known view slot:
effective settings/ranges, FRD header/reference block, list exclusions, distance
and geometric rejections, LOD counts, buffer failures and accepted allocation
routes. `lodAuto` versus `lodForced` distinguishes the distance-based selector
from an LOD already encoded in the candidate entry; Full does not rewrite that
entry. Accepted routes are not proven visible pixels. It records at most
12 report batches, 16 rejection/LOD-to-accepted transitions and 8 reference-block
changes. A 512-entry diagnostic tracking array per view is not an engine limit;
untracked larger IDs do not change execution. No per-frame dump, marker, new UI
refresh loop, waits, saved-setting writes or physics changes are introduced.

These counters distinguish decisions that actually ran. They cannot identify a
particular tree from an image, prove every individual model loaded, or substitute
for scene correlation. Bounded trace absence is not proof of unreachability.

Other changed sources include CMake/build metadata, the two native-fixture/test
scripts, `tests/web_visibility.cpp`, `tests/test_visibility.py`, the static audit,
and removal of wall-capture arming from the launcher. The prior rock code/tests
remain available but dormant. Documentation records the changed priority.

## Candidate and technical evidence

Build **nfs3-modern-visibility-diagnostics-20261028T233500Z**, separate
`build/web-modern-visibility-diagnostics`, at
**http://127.0.0.1:8001/nfs3hp.html**. All supported modes through 1280x720 remain.
Release compilation/link and the native range/LOD observer probe pass. The probe
checks full CPU/FPU/flags and guest image preservation, distinct branch counters,
candidate-list exclusions and the automatic 12-report cap. The 32 Python tests
check labels, caller instructions and insertion of guarded hooks before retained
instructions. Existing sampler/fog/video/selection/config/storage/fullscreen and
launcher/runtime regressions pass outside a browser. No game main/browser,
visual result, audible assessment or completed race is claimed.

All **98 generated C++ files** match the prior translation exactly after removing
only the eight guarded observer calls and the new observer-header include. No
native instructions, jump destinations or resource data were removed/replaced.
HTTP sizes/SHA-256 for HTML, JS, WASM and data match the candidate manifest,
including build ID, no-store and pthread-isolation headers. The shader and data
bundle remain identical to the prior candidate. Ignored evidence is recorded in
`local/visibility-diagnostics/source-state.json`, `generated-equivalence.json`
and `http-artifacts.json`.

To reproduce, run `disassemble_nfs3hp_modern.py` and
`scripts/generate-visibility-probe.py` with the approved local Python into fresh
ignored output paths. Select those paths with `NFS3_MODERN_DISASSEMBLY_DIR` and
`NFS_WEB_VISIBILITY_FIXTURE` in a separate CMake build, with
`NFS_WEB_VISIBILITY_TRACE=ON`, `NFS_WEB_API_TESTS=ON` and the existing Modern data
directory. Build `nfs3hp` and `web_visibility_test`; run the latter only through
`scripts/run-web-probe.cjs`, then write/verify metadata with the existing scripts.
Ordinary builds can keep the observer option OFF. No new dependency is needed.

Checkpoint e346c6a and all prior pending work are retained, without commit/push.
CRT and Credits → More remain deferred. The rock test is not requested.

## Historical manual proposal (superseded by the bridge comparison)

The supplied Original reference was Medium. Reload the new build, keep the same
car/camera/weather, fixed Fog Original or Off and 1280x720. In **Options → Graphics**,
explicitly change **View Distance to Full**, confirm Done and enter
the same circuit. Leave Horizon/detail as they were. If the menu was already
Full, report that rather than changing another option to manufacture a result.

Drive **15–30 seconds from the same starting point through the stretch where
trees appear**, comparing onset with the previous Medium/Original observation.
Download the log and report whether the same objects appear earlier, at the same
place, or change shape instead of appearing. A single short continuous clip of
that Full pass is useful if the onset is difficult to describe. No markers,
pause-menu capture, full race or repeated diagnostic buttons are needed.

The automatic log must confirm Full and its effective range for the relevant
view before any benefit is claimed. This is a test of an existing native option,
not a confirmed port fix or a custom extension. The user may restore Medium
afterward through the same menu; the build never silently rewrites it.
