# NFS III Modern graphics: passive validation preview

Game: **Need for Speed III: Hot Pursuit (1998)**, Modern Patch 1.6.1.
This is observational preparation, not a new rendering feature or a claim of
Windows visual parity. The previously accepted FIFO pause fix is preserved.
No free/orbit camera is available or introduced.

Build **nfs3-glide3-graphics-validation-preview-20261102T194504Z**:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-graphics-validation-preview-20261102T194504Z/nfs3hp.html?graphicsAudit=1>

The query enables the passive metadata observer before Start. Omit it or use
`graphicsAudit=0` to disable that observer; no game preference is changed.
Detailed native raster witnesses are now a separate `raceWitness=1` opt-in,
off by default. Do not enable verbose diagnostics, frame capture or witnesses
for this routine manual session. The mirror-ground checkerboard investigation
is closed; this preview neither targets nor changes that original material.

## Reused diagnostics and actual additions

Existing instrumentation already supplies build/backend identity, verified
context/viewport/drawing-buffer records at mode changes, CSS/fullscreen state,
native requested/applied dimensions and18 applied graphics values. These cover
Car Detail, Rear View Detail, View Distance, Horizon, Effects, native Fog,
lighting/chrome/projected-texture options, View Angle, Frame Size and rear-camera
setting. Existing clock/scheduler/VM/proxy summaries, file/upload errors,
category attribution and Download log history remain in place.

The only new renderer observations are:

- Successful texture-upload metadata: context, virtual TMU source, GL object,
  dimensions, format, single supplied LOD and texel alpha range. Upload and bind
  failure counters retain the original error paths/messages. The format/edge
  histogram includes all successful uploads while enabled; only12 individual
  upload records are retained per window. Logical resource retirement and a
  global lifecycle epoch are counted. These are GPU-upload/resident descriptor
  observations, not files merely downloaded into MEMFS.
- Actual GL submission state samples: first draw per category/window and then
  every128, with at most three rotating representatives per category (24 total).
  They include target size/buffer, clip rectangle, resident texture metadata,
  RGB/alpha combiners, alpha test/reference, blend factors, depth state, filter,
  Wrap/Clamp, mip state and native/port fog state. They are **not per-draw logs**
  and are not a complete/statistical material inventory. Exact submission and
  vertex counts are separate from sampled state coverage.
- One `[graphics-validation]` publication per existing five-second observation
  window, with a shared monotonic timestamp, configuration/session/phase tags,
  mixed-window indicator and serialization cost. The existing race observer
  publishes under the current VM ownership; the browser reads only a bounded
  coherent cached snapshot. Download never acquires VM for this information.
  The launcher deduplicates cached publications by their monotonic timestamp;
  waiting in an intro must not count the same old window repeatedly.

`graphics_audit.h` uses fixed storage, no guest reads/GL queries or allocations
per draw, and no extra synchronization or timer per submission. Selected
samples read already-owned renderer metadata; serialization occurs only at
publication. Publication capacity is32KiB; failures retain the previous snapshot
and report explicitly. History/export bounds are unchanged. Per-category quotas
prevent main-track traffic from consuming every mirror/vehicle representative.

### Interpretation limits

- Categories reuse the previously verified native provenance tags:
  unknown, track main/mirror/other, vehicle pipeline main/mirror/other and mixed.
  A vehicle-pipeline count is not a car count or proof of a particular wheel.
  Unknown/Mixed stays explicit. No HUD/shadow/headlight label is guessed from
  a blend factor or clip shape.
- TMU/GL identifiers are not asset names, car IDs or model-LOD identities.
  `resourceEpoch` is global lifecycle information, not a per-texture generation.
  A retained source may have uploaded in an earlier window.
- **Actual per-car selected model, individual wheel angle/rotation and model
  LOD are not identified by these existing consumers.** High is a reliable
  native option value, not proof that every improved wheel/model was drawn.
  No unverified guest offset or added hot-path engine hook claims otherwise.
- Actual active camera name/numeric FOV angle is unresolved. View Angle,
  Frame Size and rear-camera **settings** are recorded as native indices;
  they must not be mistaken for the currently selected main camera. The HUD
  consumer can be observed, not every HUD element's semantic identity.
- A configuration snapshot is the last one observed inside the native race
  scope, not the current menu draft. Before one exists, `graphics` is null.
  Mode-opening logs and sampled target dimensions remain distinct.
- Main target viewport comes from the actual bindTarget command contract and
  existing opening measurements; no new getParameter/readback is made. The
  mirror uses its own native view/projection and clipping; a small clip does
  not imply a separately changed GL viewport or name a semantic pass by itself.
- Batch-level CPU culling is marked unknown (`4294967295`), because CPU cull
  values can differ between primitives within the same compatible GPU batch.
  The mip setter is recorded at GPU-state establishment; both supported modes
  select the one supplied level. No chain, generated mip, larger texture,
  format or visual setting is added.

## Manual procedure — one short race, existing controls only

1. Open the URL above and verify the build ID. The page must log
   `[graphics-audit-mode] enabled`. Keep **1280x720**, High graphics,
   **View Distance Full** and **Fog Original** for this comparison. Change
   settings only through the game's menus. If Car Detail changes, follow the
   patch's game-restart requirement: wait for confirmed saving, reload, then
   start. Do not silently reuse an unconfirmed draft.
2. Use Hometown, an original car and the normal single-race settings you have
   been testing. Keep the ordinary exterior camera already configured. After
   the start, drive behind a nearby opponent and take **capture A** showing
   the main view, HUD and mirror. Include the player shadow and vegetation/
   cables if they naturally appear; no orbit/side-on wheel close-up is required.
3. Continue driving about45–60 seconds. If a car naturally appears in the
   rear-view mirror, take **capture B** then, keeping the normal view. If none
   appears, report that limitation rather than forcing an unavailable view.
   Optionally take an In Car image only if that view is already in your camera
   cycle: use the game's assigned **Camera view** control, not an assumed
   function key. No camera reconfiguration or extra camera is required.
4. **Download log while still in the race.** No markers, console, exact manual
   timing or completed race are needed. Return the complete log, captures and
   the car/circuit/view names you actually used. Say whether an opponent was
   visible in each image and whether an obvious current artifact remains.

These controls/names are present in the actual English resources: action77 is
`Camera view`; camera types147–152 are In Car, Bumper Cam, Heli Cam, Roof Cam,
High Cam and Low Cam. Their presence in resources does not mean all six are in
the user's configured cycle. The default documented Modern cycle is In Car /
Heli Cam. **Look behind** is a separate existing control, not a free camera.

Wheels that are hidden or too small in those views remain visually unvalidated.
The log can establish native High settings, vehicle submissions, texture sizes
and passes, but cannot prove the unobserved wheel animation. No request is made
for an impossible view. A photo of an actual artifact plus this bounded metadata
can justify one subsequent targeted capture; no capture is automatically armed.

## Isolation and verification

The new preview reuses the existing Glide3 persistent profile
`/nfs3-glide3-user`, without importing Glide2 `/nfs3-user` or resetting settings.
No native save format, physics, simulation clock, FIFO admission, Draw/Dispatch
sampling, batching, shader, fog formula or rendering state is changed. Temporary
and stable previews, main URL and reference resources remain available.
Automated startup must use only an explicit `/nfs3-storage-test-*` namespace;
no automated test may open real user data or drive a race.

Source changes are limited to the new `graphics_audit.h`, observation hooks in
`draw_pipeline.h`, cached publication/opt-in wiring in `race_clock_observer.h`
and `game_preview.cpp/html`, isolated harness/CMake support, its startup runner,
and the audit tests. The previous compatibility report is preserved separately.

Final technical results:

- 58 relevant host checks pass, including the new bounded observer and production
  launcher collector tests (pending/new/cached/busy/disabled publications).
- Six Node/WASM probes pass: real guest threading/TLS/graphics retirement,
  FIFO admission, SDL input delivery, native Fog, nested Fog menu and native
  configuration writer. No game/race is executed by those probes.
- The audit-enabled Safari THRASH probe passes retained RGB565, ARGB1555 (29),
  ARGB4444 (42), line (19), raster (5), original fog (15), five-level fog (52),
  alpha/depth, LFB, opacity, state/sampler/ownership and640/720 transitions.
  Its aggregate captures295 actual GL submissions and41 valid uploads covering
  all three formats; four upload and four bind rejections are intentional
  negative cases, not failures of the real game.
- The full640x480 RGBA readback exactly matches the pre-audit FIFO reference:
  1,228,800 bytes, SHA-256
  `964d06367cbf3bc8ed3c323a1a98d13726cb2e023268eb1d00bb7ac669030f15`.
  This is a synthetic GPU equivalence result, not Windows scene acceptance.
- Final Safari Start-only observation runs20 seconds with the audit enabled
  and `/nfs3-storage-test-graphics-validation-20261102-final` exclusively.
  The intro starts and the coherent pending-race report publishes once without
  duplicate windows, raster witnesses, fatal errors or snapshot failures.
  Its empty/intro report serialization is0.5ms; this is not a loaded-race cost.
  Model/option data not yet observed is null/explicitly unknown.
- CPU microbenchmarks exercise fixed500/3000 synthetic metadata submissions
  with interleaved on/off collection. They measure only bank bookkeeping,
  excluding real guest conversion, texture-map lookup, table hashing, GPU work
  and loaded-report serialization; no race performance improvement/acceptance
  is inferred. Actual overhead remains observable through serialization and
  the retained log/CPU/window metrics during the user's race.
- All311 compiled source fingerprints and staged artifact hashes/HTTP lengths
  match the final build;265 pre-existing main/preview artifacts are unchanged.
  Ignored evidence remains under `local/graphics-validation-v1` and
  `local/glide3-feasibility`. No real user database was used by automation.

The user's upcoming screenshots and race logs are still required for visual
validation. No race, camera cycle, wheel animation or audible quality was
validated by this automated startup.

No commit or push. No game/menu/race navigation is automated.

## Manual follow-up: audit disabled in the supplied session

The user's `194504Z-browser-log.txt` (1,621,815 bytes, SHA-256
`31c3920537e5b22972a3fa1f9c82c434187d0e8ff684f5fae431d58ef343a005`)
starts at19:54:04.059 UTC and reports `[graphics-audit-mode] disabled` at
19:54:04.425. It has no `[graphics-validation]` publications or diagnostic
snapshot error. The ordinary graphics/clock reports remain usable. The user
reports no obvious general rendering failure and a near-real-time clock sample;
materials/vegetation are not investigated by this activation follow-up.

The existing server access log resolves the URL ambiguity. At14:53:39 EST
(19:53:39 UTC), it received the URL with `graphicsAudit=1&utm_source=chatgpt.com`.
Subsequent page requests omit the query, including the exact14:54:04 request
matching this session. All are HTTP200, not a redirect removing parameters.
No launcher/history code rewrites the query. This establishes a parameter-free
page load, not which browser/user action removed the parameter.

The served HTML enables this observer only when
`new URLSearchParams(location.search).get('graphicsAudit') === '1'`. It then
passes1 to the native request setter before Start; the guest applies it before
initialization/at its existing sampling boundaries. An isolated check of the
actual served parser/setter returns1 for `?graphicsAudit=1`, also with the
tracking parameter, and0 for no query, `=0` or `=true`.

The **same unmodified build** was subsequently checked in Safari with the
parameter present: `[graphics-audit-mode] enabled` and a real native aggregate
publication are observed. Only Start/intro was exercised; no menu interaction
or race. Storage was exclusively
`/nfs3-storage-test-graphics-activation-20261102`. Staged artifact hashes still
match the original manifest.

No activation defect is reproduced, and no code change/rebuild is required.
Use the complete URL above and check for `enabled` before starting another
manual race. `raceWitness=1` is neither necessary nor requested: it is a separate
detailed trace. Evidence is retained under ignored
`local/graphics-audit-activation-v1`. No physics/rendering change, commit or push.
