# Six confirmed fog levels in Modern Glide3

This report describes the preserved power-10 candidate below. The subsequent
[CastillayLeon opacity-floor candidate](modern-glide3-castillayleon-affine.md)
changes only that level to `0.85+0.15*f`; the other five levels are retained.

## Delivered candidate and scope

Build: **nfs3-glide3-fog-six-preview-20261102T132946Z**.

URL: <http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-fog-six-preview-20261102T132946Z/nfs3hp.html>.

This is a new persistent Glide3 preview, not a replacement for the principal
Glide2 URL, temporary reference 010101Z, persistent reference 021746Z, or any
older preview. The existing `/nfs3-glide3-user` IDBFS namespace is reused so that
confirmed Glide3 preferences survive builds; `/nfs3-user` is never imported or
shared. Automated persistence/startup tests use only explicit
`/nfs3-storage-test-*` namespaces. Native save-game formats and coverage are
unchanged. No commit or push was made.

## Density and state contract

The only selector is **Options → Graphics → Advanced Graphics → Fog**.

| Stored ordinal/name | Display | Applied opacity |
| --- | --- | --- |
| 0 / `off` | Off | 0 |
| 1 / `original` | Original | f |
| 2 / `medium` | Medium | 1 − (1 − f)² |
| 3 / `high` | High | 1 − (1 − f)³ |
| 4 / `extreme` | Extreme | 1 − (1 − f)⁵ |
| 5 / `castillayleon` | CastillayLeon | 1 − (1 − f)¹⁰ |

`f` is the opacity interpolated from the unchanged native table at fragment Q.
Glide3 still uses `gl_FragCoord.w`, with clip W = 1/Q. The port transformation
occurs **after** table interpolation and before RGB fog mixing. Neither table
bytes, fog color, texture/color combination, alpha, blending, depth nor native
pass eligibility is changed. Disabled native fog and missing tables remain
unfogged at every level. Off has an explicit no-mix branch; Original bypasses
all enhancement arithmetic and remains the first-run default.

The existing shared C++/GLSL expression in `include/lib/glidefog.h` supplies all
six transformations to both renderers. The old 2/3/5 calculation branches are
unchanged. Power 10 uses r²/r⁴/r⁸ for f ≥ 0.125 and the stable geometric sum
f × (1 + r + … + r⁹), r = 1 − f, for smaller f. This avoids subtractive loss
at tiny opacities. Switching to the monotone complement expression earlier also
avoids one-to-three-ULP reversals near saturation, caught by a 100,001-point
monotonicity regression. It changes no original table and cannot accumulate between
selections. Medium through CastillayLeon are port enhancements, not original
Modern Patch settings or a claim of Windows appearance parity.

Glide3 captures the checked atomic confirmed level in each submitted draw-state
snapshot. GPU-state equality and deltas include that level, so pending vertices
flush using their previous uniform before a different level is applied. One new
uniform location belongs to the existing program/context cache (nine locations
instead of eight); values update on full establishment or a level delta. There
are no new per-primitive uniform queries, locks, readbacks or timing scopes.
Draw/Dispatch sampling, batching, context ownership, alpha=false, resource
lifetime and existing synchronization boundaries are retained.

## Menu, derived resources and persistence

The existing redirected native draft list now contains six IDs plus a zero
terminator. Its owned allocation grows from 16 to 18 bytes. ID 1960 is appended
after the five existing added strings; every previous string ID/value is
preserved. The checked table count becomes 1961. Advanced's existing Fog cascade
capacity becomes six; the main Graphics menu keeps its original nine rows and
Advanced link at index eight, with no Fog selector. Pause has no duplicate Fog
selector. No external launcher selector is restored.

All six text resources and the one changed Advanced menu are derived copies.
New labels remain English in all six supported language tables; existing
localized strings remain intact. `stage-fog-menu.py --upgrade` accepts only the
verified five-level Advanced-only overlay, verifies its asset manifest and
creates a **new** output. It rejects unsupported/already upgraded inputs.
Fresh overlays from native Modern resources also produce six labels.

The game continues to store only 0/1 in its original Fog boolean. Draft editing
does not change the confirmed renderer level. Advanced Done remains provisional
until parent Graphics Done. Child Cancel/Escape restores that child's entry
draft; parent Cancel discards all unconfirmed edits. Reopening reads the
confirmed preference. The original capability/pass cache is recomputed through
its existing native fragment.

The named preference is appended in schema 2, without a database/schema reset
or migration. All five earlier names/ordinals retain their meanings. The
existing controller, serialized immutable snapshots, transaction confirmation,
error/uncertain states and Web Locks remain authoritative. Done requests saving;
**Saved locally** appears only after the existing transaction completes. Older
five-level binaries cannot interpret the newly introduced name; do not use them
to edit a profile after saving CastillayLeon. They fail validation rather than
silently reinterpret that value or erase the database.

Reproducible data preparation (original inputs stay untouched):

```sh
local/modern-tools-py313/bin/python -B scripts/stage-fog-menu.py \
  --upgrade --source local/web-data-fog-advanced \
  --output local/web-data-fog-six-shared-v1
```

That shared six-level overlay retains the Glide2 driver selection. For the
independent Glide3 candidate, the equivalent new derivative is
`local/web-data-glide3-fog-six-v1`: its copied `nfs3.ini` selects `nglide`, the
pinned reference `drivers/nglide` directory is copied in, and its asset manifest
is regenerated after composition. The verified game/driver generation v18/v7
is reused without editing generated C++ or DLLs. CMake uses this data directory,
the new six-entry native-menu fixture, persistent storage ON and the separate
`build/web-glide3-fog-six-v1` output. `stage-glide3-game-preview.py` fingerprints
the compiled inputs and artifacts into the new preview manifest. No existing
staging tree or local reference is overwritten. Glide2 inherits the common
formula/menu changes in source; its served stable binary is deliberately intact.

## Technical evidence

- 56 host tests pass: translated-driver contracts, menu/resource structure,
  independent table lookup, uniform lifetime, state deltas, persistence and
  related generator/thread/diagnostic regressions.
- Node/WASM Fog, native menu navigation, configuration writer and real SDL guest
  thread tests pass. The six-entry list wraps correctly; nested Done/Cancel/
  Escape/reopen preserves the CPU, boolean, native eligibility cache and commit
  count. Numerical tests cover limits, invalid values, monotonicity, two backends'
  shared expression, raw-table ownership and nonaccumulation.
- Safari probe `nfs-glide3-fog-six-20261102-v3` retains all 15 previous fog samples
  and adds 39 samples for six levels, two different tables, variable Q, texture
  modulation, alpha preservation, native Off, missing tables and consecutive
  level changes inside a held batch lease. All pass against independent node
  search/double-precision power predictions (RGBA tolerance two byte values).
  Original → six-level cycle → Original is additionally **byte-identical** for
  both complete 640×480 RGBA images, 1,228,800 bytes each.
- Cross-build Original comparison against the immutable
  `nfs-glide3-draw-sampling-20261102T010022Z` probe is byte-identical over the
  full 1,228,800-byte synthetic THRASH scene, including fog, mirror clipping,
  alpha/depth, texture replacement and LFB/finish paths. SHA-256:
  `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`.
  The explicit runner option copies existing probe readbacks only; that run's
  timings are excluded from performance results. No screenshot/game capture
  or extra operational readPixels is added.
- Safari CPU/GPU regressions pass for RGB565, ARGB1555 (29 samples), ARGB4444
  (42), lines (19), raster contracts (5), opaque presentation, LFB, depth,
  sampler/state deltas, serialized leases, program/context recreation and
  real THRASH video-mode changes through 1280×720.
- Real Safari IDBFS tests confirm each of the six named levels after a completed
  transaction and page reload in random isolated test namespaces. Native bytes
  are retained. Access/schema/corruption, held and consecutive writes, uncertain
  outcomes, actual transaction/request aborts, retry and cross-tab lock tests
  also pass. Existing five-name compatibility/schema-1 migration are covered by
  the controller tests. This does not validate native saved races/ghosts/replays.
- Interleaved before/after synthetic THRASH sampler-state runs give four retained
  samples each: median **8.24 ms before / 8.12 ms after**, ranges 7.52–8.74 /
  7.38–8.90 ms per identical 16-frame workload. Each has 2,128 GL draws;
  GL requests rise from 8,864 to 8,912 because of the new uniform on 48 full
  state establishments. The scene includes fog and mirror/alpha/depth/LFB
  transitions. These short CPU wall measurements overlap submission/waits,
  are not GPU-only time, and show no evident regression rather than proving
  race performance or the cost of dense custom fog on every device.
- The new persistent game preview is checked by Start-only Safari automation
  using an explicit synthetic storage namespace. It observes the natural intro
  without navigating menus or starting a race. No manual six-level game-menu,
  scene appearance, race performance or Windows equivalence is claimed.

Evidence is retained under `local/fog-six-integration-v1`, the probe context
logs, and `local/storage-test-q7nznq5g`. These are ignored test outputs, not
resources to commit. All 985 pre-existing served artifact hashes match the pre-change snapshot.

## Files changed in this increment

+- Shared formula and preference: `include/lib/glidefog.h`, `web/fog-state.js`,
+  `web/user-storage.js` (only the appended allowed name in this increment).
+- Glide3: `draw_contract.h`, `state_delta.h`, `program_uniforms.h`,
+  `draw_pipeline.h`, `storage_profile.js` under `experiments/modern-glide3`.
+- Shared native menu and reproducible staging: `src/nfs3hp/web_fog_menu.cpp`,
+  `scripts/fog_menu_resources.py`, `scripts/stage-fog-menu.py`.
+- Technical fixtures: `experiments/modern-glide3/fog_probe.h`,
+  `query_cache_probe.h`; `tests/web_fog.cpp`, `web_fog_menu.cpp`,
+  `glide3_state_delta.cpp`, `glide3_program_uniforms.cpp`, `test_fog_menu.py`,
+  `glide3_persistence.cjs`, `glide3_persistent_launcher.cjs`.
+- Checkers: `scripts/check-web-fog-state.cjs`, `check-video-settings-storage.cjs`,
+  `analyze-fog-log.py`, `check-modern-glide3-preview.py`, `check-safari-storage.py`.
+- This report and historical-scope links in `in-game-fog-menu.md`,
+  `modern-glide3-fog-levels-review.md`, `modern-glide3-persistence.md`.
+
+All other pending work is preserved. No generated C++, reference resource,
+original executable, DLL, physics, timing or native save-game code is changed.
+
+## Focused manual validation

1. Open the candidate URL and Start. In **Graphics → Advanced Graphics → Fog**,
   check the order Off, Original, Medium, High, Extreme, CastillayLeon. There
   must be no external selector or duplicate main-Graphics Fog row.
2. Select CastillayLeon, Done in Advanced and Graphics, wait for **Saved locally**,
   reopen and then reload: verify the confirmed selection survives. Keep all
   other settings unchanged. Change to another level, cancel Advanced and then
   Graphics, and reopen to verify the previous confirmed level remains.
3. At one stationary point in a race, compare the six confirmed levels through
   the existing pause/Graphics flow, returning to Original at the end. Native
   unfogged HUD/passes must stay unchanged. No completed race, marker or console
   is required. Download the log while the scene is present; report any menu,
   cancellation, storage or unexpected pass change. Visual appearance and race
   performance remain for the user to assess.
