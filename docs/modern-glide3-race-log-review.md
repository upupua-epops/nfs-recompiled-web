# Manual race clock evidence and recorded raster replay

Game preview remains **nfs3-glide3-game-preview-20261031T122846Z**:
http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T122846Z/nfs3hp.html

This increment analyzes the user's manual race and adds optional technical
replay tests. It does not rebuild/promote the game, change the renderer's
operational equations, alter physics/clocks, cap FPS, or write real saves.
Main and preview artifacts remain unchanged; MEMFS isolation and the context
ownership/state reuse improvements are retained. No race was automated.

## Log and timing interpretation

Input: `nfs3-glide3-game-preview-20261031T122846Z-browser-log.txt`, 519 lines,
SHA-256 `a7cf9a611f5c06ab6fefa0a8a4e6f0e754be2d1b3a880ddf0e447ed603b4c9c1`.
The final worker publication is fresh (`fresh=true`). There are no recorded
abort, assertion, browser-error or missing-Glide-contract messages in this log.
The user drove a race; neither a completed race nor audible quality is claimed.

| Quantity | Final recorded value | Independent arithmetic |
| --- | ---: | --- |
| Valid monotonic real duration | 78.34330005 s | Excludes initial load/countdown/boundaries |
| Simulation duration | 78.34375 s | 5014 / 64 exactly |
| Simulation/real | 1.000005743 | +0.00044995 s total, +0.0005743% |
| World updates | 5014 | 64.00036757 updates/valid real second |
| Presentation requests | 5014 | Counted separately, not assumed unique visible frames |
| Displayed HUD valid duration | 78.31523999 s | A separate sampling interval at the actual formatter consumer |
| Displayed HUD advance | 78.328125 s | 5013 / 64 |
| Displayed HUD/real | 1.000164527 | +0.01288501 s, less than one 1/64-second tick |

The observer's conservative endpoint bounds are about 0.1175% for world time
and0.1346% for HUD time. Both deviations are well inside those bounds. The
largest valid sampling gaps are 30.400ms and 37.100ms, respectively. The measured
result rules out a sustained accelerated **world clock during these valid
intervals**, not every possible physics, motion or animation defect. HUD time
comes from the same game clock; it corroborates the displayed units and route,
but is not an independent physical simulation reference.

Two adjacent complete windows deserve separate mention:

| Valid real duration | Updates | Simulation advance | Ratio |
| ---: | ---: | ---: | ---: |
| 5.004379883 s | 309 | 4.828125 s | 0.9647798754 |
| 5.002159912 s | 331 | 5.171875 s | 1.033928361 |
| Combined 10.006539795 s | 640 | 10 s | 0.9993464479 |

They show a temporary deficit followed by a surplus. This is compatible with
irregular scheduling/catch-up and might contribute to perceived changes in
motion, but this log does not demonstrate its precise cause. Do not describe
all short windows as perfectly paced, or apply an FPS limit to correct an
unproven speed problem. The final average is not evidence of uniform pacing.

Excluded time totals 22.39285986s, with only outside-race/countdown reason counts.
The one gap/visibility break, initialization rollback and initial car/lap
identity changes already appear before the first valid race window. All active
samples retain lap 0; these counters are not proof that the user changed laps or
paused in the measured race. No active pause/hidden/finishing exclusion is
reported in this session. Periodic log timestamps are launcher collection times;
the worker may have published earlier. Some intermediate windows can be missed
or repeated by collection. The fresh final cumulative values, not a sum of
periodic snapshot totals or their Date timestamps, are the aggregate reference.

The installed pthread SDK implementation of `emscripten_get_now` is
`performance.timeOrigin + performance.now()` (`src/lib/libcore.js`, SDK branch
PTHREADS && !AUDIO_WORKLET). It normalizes worker time origins and bypasses the
guest SDL integer clock, rather than using guest elapsed values as the reference.

## Physics, motion and animations: checked boundaries

- The game executable is the same pinned Modern image used by the functional
  variant (`240a083a...596dca6`). Comparing generated game sources against
  `build/modern-fog-menu-v2/disassembly_modern`: 63 C++ files are byte-identical.
  Four differ: constructor/mapping, movie observer, HUD observer and race-loop/
  pause observers. Adapter round-trip tests verify native instructions and CPU
  writes in the race source are preserved.
- Shared timer and x86 primitive sources have no pending changes relative to
  HEAD. Both profiles retain MMX ON, pedantic FPU OFF and optimized builds.
  No numerical precision, MMX/FPU mode or scheduling change was made here.
- Native4c4a97 dispatches the `[7d368c]` callback list each world tick;
  4c4a6a/4c4a7f dispatch `[7d3690]` on even ticks. The generic4be3a0 dispatcher
  invokes registered callbacks. These are game update paths before presentation,
  not new physics integrators implemented by the WebGL backend. This observation
  does not count every internal integration performed inside a callback.
- All 99 staged car-model/spec files compare identically between the functional
  derived data and preview staging. Their INI difference is only the selected
  driver (`webglide2` versus `nglide`). This does not inspect or modify the
  user's real IndexedDB settings, tuning or runtime choices.
- The preview uses temporary settings and its captured main clip is640x480.
  The functional route has separately validated1280x720 and persistent settings.
  Current in-memory FOV, selected camera and tuning are not recorded here.
  The existing Modern FOV selector at4dbc94 supports Auto/75/90/105; a different
  projection/camera is a concrete comparison hypothesis, not a demonstrated
  explanation of the user's impression.
- The backend consumes positions, colors and texture coordinates; it does not
  add a vehicle integrator or a wheel animator. No positional/velocity/wheel
  phase trace paired with an equivalent reference is present in this log.
  Identical source and a normal clock therefore do not establish identical
  trajectories or every animation's rate. If a specific motion discrepancy
  persists, the discriminating test is state at equal native tick counts with
  matched car, tuning, input sequence, seed and camera, not a visual comparison
  between arbitrary FPS runs. No additional manual run is required now.

A representative racing window at12:39:25 has320 presentation requests,
960 acquisitions, zero uniform-location queries and91.289ms nested lease time.
The bridge improvement is retained. Its4,066,235 instrumented GL entries are
not FPS, synchronous-proxy counts or a reason to change the game clock.

## What the raster witnesses actually contain

All 17 records are at tick513 and presentation counter4494, at the beginning of
active racing. They are an incomplete command sample, not a whole frame. All
recorded vertex alpha values are1. All use Z mode 1, cull 0 and rejected 0.

| Records | Actual state | Interpretation and limit |
| --- | --- | --- |
| 1–2 | Main clip0,0,640,480; untextured color/alpha combine0/0; Z ALWAYS 7; depth write 0; fog 0; Q≈0.000667; alpha GREATER 0; SRC_ALPHA/ONE_MINUS_SRC_ALPHA | Colored sky-gradient triangles. Bound ARGB4444 source is ignored by both combiners. These draws cannot be rejected by W-depth sentinel logic, the Z comparison or CPU culling. |
| 3–8 | ARGB1555; textured combine1/1; bilinear; wrapS/T; GREATER 0; standard alpha blending; Z ALWAYS/no-write; fog 2 | Textured horizon/cutout-style draws. The log does not include their pixel data or uniquely identify each material. Filtered partial alpha is allowed by these exact states. |
| 9–16 | ARGB4444/ARGB1555; textured combine1/1; bilinear/wrap; GREATER 0; standard blending; Z LEQUAL 3/write 1; fog 2 | Textured world polygons, not positively identified as the troublesome shadows or car. None demonstrates the observed rectangle's cause. |
| 17 | Mirror clip224,2,416,67; untextured combine0/0; Z ALWAYS/no-write; fog 0; RGB120,182,239 | Mirror background sky, **not** the apparently transparent car. |

The diagnostic role `alpha-pass` was selected from bound texture metadata even
when the texture was not consumed (records1–2). It is not proof of actual partial
fragment alpha. Format/range0..255 is not the pixel alpha of a particular sample.
The16-record alpha quota was filled before the mirror background; the records
contain no identified mirror car, no vertex-alpha<1 draw, no full shadow pass
and no later scene evolution. Do not silently turn these labels into material
identifications or declare the car opaque from the captured background.

The recorded alpha-test mode 4 maps to GREATER in Glide and to D3DCMP_GREATER5
in the supplied nGlide1.05 entry10011591–10011596. Reference-value handling at
1001165f–1001166d masks to8 bits and sets D3DRS_ALPHAREF. These checks agree with
the implemented subset; no need for a different alpha threshold is demonstrated.
Static reference checks do not establish nGlide2.10 output or visual equivalence.

Normalized coordinates remain meaningful: record9 has unclipped coordinates
near0.03125 and0.96875, while record16 has T≈3.968744. The latter is a real
request for repetition under wrap, not evidence to clamp every material.
No texture dimensions are inferred solely from TMU addresses. Transparent RGB,
filtering, fog and alpha-state differences remain possible explanations for
edges; no texture pixel samples or Windows comparison prove one here.

## Three log-derived GPU replays

Optional probe **nfs-glide3-recorded-sky-20261031T125003Z**:
http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-recorded-sky-20261031T125003Z/index.html?mode=pattern

`scripts/analyze-glide3-race-log.py` independently checks summary arithmetic and
parses witnesses as data. It generates an ignored `recorded_sky.h` from the
three untextured/unfogged records, validates their captured state combination,
and computes a pixel oracle by screen-space barycentric RGB interpolation.
No original asset or log is added to Git. The fixture fingerprint and input log
hash are recorded separately from operational game artifacts.

The replay reverses the known native conversion for the recorded input values,
then executes actual THRASH_drawtri conversion → Glide3 → WebGL2 → native
THRASH_pageflip. The log contains only emitted triangle vertices, so the replay
does not invent a missing fourth quad vertex or full fan. Its state is explicit
from the record, not claimed to be reconstructed by a fresh game initialization.
Source ST is irrelevant in these untextured draws. The rounded witness numbers
are not a bit-exact capture of the original guest floats.

Safari26.2 results (front storage **and** presented canvas RGB match):

| Witness / pixel | Independent expected RGBA | Read front RGBA | Canvas RGBA |
| --- | --- | --- | --- |
| 1 /19,174 | 174,197,193,255 | 174,197,193,255 | 174,197,193,255 |
| 2 /98,150 | 155,191,209,255 | 155,191,209,255 | 155,191,209,255 |
| 17 /352,24 | 120,182,239,255 | 120,182,239,255 | 120,182,239,255 |

Thus these samples retain nonblack color with the actual small-Q range and
captured state. This excludes a conversion/small-Q precision failure for those
samples. It does not exclude another draw overwriting the sky, missing coverage
elsewhere, an unrecorded state transition, or a sequence-specific state-cache
problem. The partial replay does not reproduce the preceding full game sequence.
Existing native-quad tests remain separate and still pass.

No recorded triangle covers candidate upper-sky pixel320,96 (640x480). This is
not proof that the game never draws there: the witness set is deliberately
incomplete. It identifies the missing evidence rather than an original-resource
hole. The three nonblack replay points are outside that candidate band.

## Findings and next bounded step

- **Clock:** normal average in this manual session; short cadence variation is
  observed. No rhythm/physics/FPS correction is justified by this evidence.
- **Black band:** W sentinel rejection is ruled out for the captured sky draws;
  local conversion/color reaches GPU correctly. Whole-frame coverage and later
  overwrites at the band remain unresolved.
- **Light edges:** captured cutout states are identified, but alpha filtering,
  pixel content and reference fidelity remain unproven causes. No new clamp,
  alpha threshold, RGB clearing or fog change was applied.
- **Shadow rectangles and mirror-car opacity:** the actual offending draws are
  absent/unidentified in this sample. They remain separate open symptoms.

Next small diagnostic, before another broad capture: follow representative points
located from the actual black component through a single native main-view frame, recording
only covering primitives, their effective texture/alpha use, and bounded GPU
pixel checks at the sky/world boundary and final publication. This distinguishes
never-covered geometry from overwrite/state/presentation failure. The precise
sky boundary must be verified against its native callers before inserting that
probe. Do not add a clear or replace background geometry to make the pixel blue.
Do not ask the user to repeat the timing drive or use phase markers for this.

Implemented as an opt-in one-frame capture in
[One-frame sky-band capture](modern-glide3-sky-frame-capture.md). It does not use
the old illustrative coordinate as an assumed defect location. The real race
capture remains pending; the technical probes do not establish its cause.

## Changes and verification

- Added `scripts/analyze-glide3-race-log.py`, `tests/test_glide3_race_log.py`:
  independent arithmetic, duplicate-snapshot handling, finite/consistent timing,
  recorded vertex parsing, explicit fixture-contract rejection and compilable
  asset-free fixture tests.
- Added optional `experiments/modern-glide3/recorded_sky_probe.h`; scoped changes
  to its CMake, loader and draw-probe dispatch, plus fixture provenance in
  `scripts/stage-modern-glide3-probe.py`. Normal game runtime is unchanged.
- 79 Python/native tests pass. Node isolated loader/lifecycle/catalog and strict
  temporary-launcher tests pass. Safari pattern regressions retain 40 normal,
  29 ARGB1555,42 ARGB4444,19 line and15 fog samples, LFB, normal opening/reopening,
  five native-quad cases, plus the three recorded-sky samples above.
- Main/preview artifacts and the preview's actual compiled C++/header
  dependencies compare unchanged. Optional probe headers are intentionally
  separate from those game dependencies. Port8001 remains the existing project
  server. No game or menu interaction was performed in this increment.
- All existing pending work is preserved. No dependencies, commits or pushes.

Reproduce analysis with the existing tools:

```sh
python3 -B scripts/analyze-glide3-race-log.py /path/to/browser-log.txt \
  --output local/glide3-feasibility/race-review.json \
  --fixture build/glide3-recorded-sky-v1/recorded_sky.h
```

The optional existing harness profile uses
`-DGLIDE3_RASTER_WITNESS_DIRECTORY="$PWD/build/glide3-recorded-sky-v1"` and a new
`GLIDE3_PROBE_ID`; rebuild before staging. It never replaces the game preview.
