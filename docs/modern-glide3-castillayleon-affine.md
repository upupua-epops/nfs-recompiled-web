# CastillayLeon opacity floor

Historical candidate, retained intact. The level has subsequently been removed
from active source/menu/shaders. See the [five-level candidate and migration](modern-glide3-five-fog-pause-review.md).

Candidate: **nfs3-glide3-castilla-affine-preview-20261102T143426Z**.

URL: <http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-castilla-affine-preview-20261102T143426Z/nfs3hp.html>.

## Change and preserved behavior

Only CastillayLeon's density expression changes, from `1-(1-f)^10` to
`0.85+0.15*f`. The shared `NFS_FOG_LEVEL_BODY` in `include/lib/glidefog.h`
supplies both Glide2 and Glide3 shaders and their CPU reference. For a valid
native fog-enabled pass with a valid table, f=0 now gives 0.85 and f=1 gives 1.

Off, Original and the 2/3/5 optical-depth transforms keep their existing
branches. Native mode Off and missing-table exclusions remain outside the
density transform. Native table bytes, Q lookup/interpolation, RGB fog color,
alpha, textures, blending, depth and pass eligibility are unchanged. Glide3
continues using gl_FragCoord.w; no state/batch/context policy is changed.

The new definition need not exceed Extreme for every f. For example, f=0.5
gives CastillayLeon 0.925 and Extreme 0.96875. Tests retain monotonicity within
each level but no longer impose Extreme <= CastillayLeon, which the requested
formula does not satisfy. No adjustment is made to compensate for this.

The six-level Advanced Graphics menu, ordinal 5, stored name `castillayleon`,
schema 2, namespace and confirmation/cancellation flow are unchanged. Existing
preferences are reused without migration or reset. Native save-game formats,
physics, clocks, Draw/Dispatch sampling and renderer optimizations are untouched.

Diagnostic formulaVersion becomes 3 to distinguish the new level from earlier
power-10 captures. The independent log analyzer retains version-2 interpretation
and checks version-3 affine values, including native Off. This is diagnostic
metadata only; the five other formulas are unchanged.

## Technical checks

- 57 host tests pass, including historical/current log interpretation, menu,
  persistence, driver contracts and related regressions.
- Node/WASM fog, native six-entry menu/Done/Cancel/reopen, native configuration
  writer and SDL/guest-thread tests pass. Fog tests include a 100,001-point
  monotonicity/range sweep, exact CPU endpoints, unchanged other formulas,
  invalid inputs, owned tables, native Off and missing tables.
- Safari executes the actual extracted Glide2 vertex/fragment shader strings,
  linked separately with pre-change and current helpers. Fifty full-image RGBA
  comparisons are byte-identical for Off/Original/Medium/High/Extreme, across
  five tables and native On/Off. The affine f=0, 128/255 and 1 samples match
  expected GPU colors and preserve alpha. This is a shader-level test, not a
  new full Glide2 SDL/THRASH/game integration test.
- Safari Glide3 probe **nfs-glide3-castilla-affine-20261102-v1** passes all 15
  earlier fog samples plus 60 level checks. Real THRASH table/state/texture/draw
  calls exercise affine endpoints/interior, variable Q, different tables,
  native Off, alpha, queued level changes and missing tables. At f=0, red
  RGBA=(255,0,0,128), fog RGB=(32,64,128), the GPU gives (65,54,109,128), as
  predicted for 85%. At f=1 it gives (32,64,128,128). Native Off gives the
  original (255,0,0,128).
- Original remains byte-identical over the full 1,228,800-byte synthetic
  THRASH regression image from the preceding six-level candidate. Existing
  RGB565/ARGB1555/ARGB4444, line, alpha/depth, LFB, fog, serialized state,
  sampler, uniform lifetime and 640x480/1280x720 mode regressions pass.

These checks establish the requested API/shader behavior, not Windows visual
parity, race performance or user-visible appearance in all tracks/materials.
No race is started by automation. Evidence is retained in ignored
`local/castilla-affine-v1` and the isolated GPU probe directories.

## Isolation and files

The candidate has new build/probe directories. It reuses the unchanged six-level
resource layer and the existing separate `/nfs3-glide3-user` persistence profile.
Automated startup uses only `/nfs3-storage-test-castilla-affine-20261102`.
The main URL, earlier builds and their artifacts remain intact; no real user
database is opened by automation. No commit or push is made.

Runtime change: `include/lib/glidefog.h`. Diagnostic metadata only:
`src/lib/gliderenderer.cpp`, `experiments/modern-glide3/draw_pipeline.h`.
Tests/checkers: `tests/web_fog.cpp`, `tests/test_fog_log.py`,
`experiments/modern-glide3/fog_probe.h`, `scripts/analyze-fog-log.py`,
`scripts/check-modern-glide3-preview.py`, `scripts/check-glide2-fog-shader.py`.
All other pending work is preserved.

Manual check: select CastillayLeon in Graphics -> Advanced Graphics -> Fog,
confirm Advanced and Graphics, and compare it with Original/Extreme at the
same stationary race location without changing other settings. Confirm that
the HUD/native unfogged passes remain unchanged. No completed race or markers
are needed. Scene appearance remains pending this user check.
