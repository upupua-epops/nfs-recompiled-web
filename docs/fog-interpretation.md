# Fog interpretation, intensity and bounded capture

**Subsequent closure:** the supplied full log from
`nfs3-modern-fog-verification-20261028T022245Z` contains both complete tables.
[Independent verification and four web levels](fog-levels.md) records all 18
samples agreeing within 1e-7, without GPU readback or a visual-fidelity claim.
The missing-data statements and requested capture below describe the earlier
investigation; that capture has now been supplied and need not be repeated.

## Evidence and current conclusion

The user manually reports a subtle fog effect in Safari with
**nfs3-modern-fog-20261028T014837Z**, more visible in fullscreen, with graphics
settings **High**. Their supplied log excerpts show mode 2, a loaded table,
ARGB `0xff86868c`, and first-triangle reciprocal W approximately
`0.000771214, 0.000771212, 0.000691209`; other intervals show Off/no table.
No full table or complete raw log was supplied in this request or found among
local evidence / matching build log filenames. Its endpoints cannot reconstruct it.
This report does not establish original-renderer intensity equivalence, every
camera/scene or a completed race. The agent runs no game/browser/visual inspection.

**No rendering defect is demonstrated by these excerpts.** The source-scale and
interpolation review supports the existing lookup. Actual opacity remains unknown
until the complete table is captured. No table, density, color, distance, shader
blend, saved setting, resolution or simulation parameter is changed to strengthen
its appearance. This follow-up adds bounded diagnostics and technical tests.

## Checked contract and scale

References are 3dfx's [Glide Programming Guide, Fog](https://www.gamers.org/dEngine/xf3D/glide/glidepgm.htm),
the released [Glide table upload implementation](https://github.com/sezero/glide/blob/glide-devel-sezero/glide2x/sst1/glide/src/gglide.c),
and [GLSL ES 3.00 interpolation rules, sections 4.3.9 and 4.3.10](https://registry.khronos.org/OpenGL/specs/es/3.0/GLSL_ES_Specification_3.00.pdf).
They provide semantics, not copied runtime code or evidence of our scene execution.

- The pinned original driver uses modes **0** and **2**, ARGB format 0 and a
  64-byte opacity table. The checked sites include the native node helper
  `aa4830`, exponential-table generator `aa4870`, and state dispatcher `aa5990`.
  Table nodes have eye-space `W(i)=2^(3+floor(i/4))/(8-(i mod 4))`.
- Given `q=1/W`, nodes are `q(i)=(8-(i mod 4))/2^(3+floor(i/4))`. Exponent and
  mantissa select the interval; opacity interpolates in **q** within it. This is
  neither interpolation of W nor lookup based on screen Z or texture coordinates.
  Near/far saturate to the endpoint entries; the final table delta is zero.
  Byte opacity /255 yields [0,1]. Bit-exact Voodoo fixed-point quantization and
  dithering remain outside this API-level floating-point implementation.
- The driver forwards GrVertex pointers to Glide draws. The bridge copies global
  `GrVertex.oow` unchanged into `GlVertex.u2`, uploaded as the fourth GL_FLOAT
  component at byte offset 24, stride 56. Compile-time assertions check GrVertex's
  oow offset 32 / size 60 and GlVertex's offsets/size. The vertex shader copies
  that component into `v_texCoord.z`; fog consumes it directly. Texture s/t use
  a separate division by q; fog does not divide q again. Depth `ooz` follows
  another attribute and does not set fog scale. No conversion to meters is implied.
- GLSL default `smooth` is perspective-correct, not generally screen-linear:
  `v=(sum(lambda_i*v_i/clipW_i))/(sum(lambda_i/clipW_i))`. In **this actual shader**,
  the orthographic matrix's final row is `(0,0,0,1)` and the input homogeneous
  coordinate is 1. Every output clip W is therefore 1, so q interpolation reduces
  to `sum(lambda_i*q_i)`. Interpolating W then taking its reciprocal, or setting
  clip W to world W while retaining q, would change the result. No second
  perspective correction is needed here. This proof depends on the current matrix.

## Factors for the reported q values

The following are calculations from the rounded log values, not recovered table
opacities. T denotes the **unknown actual** 64-byte table.

| q | W=1/q, in the API's units | Interval / interpolation weight t | Expected opacity |
| --- | --- | --- | --- |
| 0.000771214 | 1296.656959 | 41 → 42, t=0.682214912 | `(0.317785088*T[41]+0.682214912*T[42])/255` |
| 0.000771212 | 1296.660322 | 41 → 42, t=0.682231296 | `(0.317768704*T[41]+0.682231296*T[42])/255` |
| 0.000691209 | 1446.740421 | 42 → 43, t=0.337615872 | `(0.662384128*T[42]+0.337615872*T[43])/255` |

Nodes 41/42/43 have q=7/8192, 6/8192 and 5/8192. The existing C++/GLSL bit
expression selects these same intervals/weights within float32 precision.
Tests compare it with an independent ordered-node search, including these samples.
No numerical opacity for the actual manual sample can honestly be supplied yet.
The next trace prints 9 significant digits for float32 roundtripping and full
T, allowing exact sample comparison. The first triangle need not represent the
whole scene or main-camera world geometry; it may be sky, horizon or another pass.

## Color, alpha and states

ARGB `0xff86868c` means RGB **134,134,140**, normalized to approximately
**0.525490196, 0.525490196, 0.549019608**. The alpha byte is not a fog-density
multiplier. The same tested RGB extraction supplies actual GL uniforms.

Fragment RGB is `Cout=(1-f)*CpostTexture+f*Cfog`. The shader changes only `.rgb`;
post-texture alpha, the existing discard threshold, depth and framebuffer blend
remain. Consequently even a nonzero f can have a small visible difference when
scene RGB is close to the gray fog color. This is an algebraic possibility, not
an assessment of the unavailable original image or actual table. No sRGB/gamma
or texture behavior is changed here.

Mode, color and table are value snapshots per queued batch. Mode 0 sets the
shader mode uniform to Off even if an old table remains loaded. Off/no-table
samples can be normal menus, new renderers or disabled passes; a table's existence
alone does not enable fog. Bounded logs now describe the **submitted batch**,
not only mutable current state before a swap. GPU readback is not performed.

Fullscreen changes CSS presentation, not this factor equation. For an identical
scene, q/table/state and 1280x720 backing, the computed fog is independent of CSS
size. A stronger visual impression in fullscreen does not by itself demonstrate
an intensity change. Compare both samples in the same display state.

## Hometown intensity: resources, code and open questions

The four local Hometown HRZ files match the original CD reference hashes. Their
header data, read without modification, provide:

| HRZ variant | Base RGB | Base density percent | Dynamic regions |
| --- | --- | --- | --- |
| `3tr00.hrz`, day / ordinary weather | 134,134,140 | 5 | 2 |
| `3tr00w.hrz`, day / weather | 174,167,154 | 50 | 15 |
| `3tr00n.hrz`, night | 0,0,0 | 60 | 2 |
| `3tr00nw.hrz`, night / weather | 14,14,14 | 60 | 2 |

The ordinary day header also specifies 70 percent effect on the horizon pixmap;
that is a separate field, not another fog-table opacity multiplier. Its first
region specifies density 5 → 55 → 70 around slices 150/175/200; its second
specifies 70 → 40 → 5 around 200/250/300. A stationary location cannot validate
those changes across the track. We do not ask the user to drive through them.

Pinned code evidence:

- `sub_478340` selects the N/W/NW/ordinary filename using night `6fd4c8` and
  weather `6fd4cc`, parses RGB into `55d26e/6d/6c`, base density into `55d270`
  and region count into `55d274`. `sub_478e10` starts with base color/density and
  traverses dynamic regions. The supplied RGB is consistent with the day file,
  but a color match alone does not establish the active region/table.
- `sub_431c1c` combines driver capability, the Fog option `6fd1d4` and another
  native gate into `7a3a64`. On/Off and per-pass changes remain native decisions.
- `sub_470b20` transforms a percentage p into a THRASH state-14 distance argument
  `5*clamp(100-p,1,100)*scale`. Its driver consumer inverts that argument to form
  the exponential density. This is why 5 percent is **not** simply an opacity of
  0.05 at every distance. Native horizon rendering (`47a880`) uses additional
  pass scaling and changes/restores density; Horizon level `6fbc2c` changes its
  path. View distance affects what is visible; no density multiplier from the
  user's High Car Detail setting is established.

The new context snapshot records night/weather, Fog/Car Detail/Mirror Detail,
View/Horizon level, base density, region count and cached native density/color.
It is taken at the existing bounded video snapshot point and may describe a
horizon/mirror/menu pass; it is not claimed to be the main-camera state.
The actual uploaded table and each captured batch remain decisive. The user's
current High settings are recorded as such; historical Low observations are not
used to explain this effect. Visual fidelity to the original remains open.

## Changes, checks and new artifact

**nfs3-modern-fog-verification-20261028T022245Z** is separate in
`build/web-modern-fog-verification`, retaining earlier artifacts and Debug builds.
Main URL is **http://127.0.0.1:8001/nfs3hp.html**; all follow-up changes remain
uncommitted after checkpoint e346c6a. There is no new resolution or visual tuning.

- `include/lib/glidefog.h`: table identifier (FNV-1a-32, not security hashing) and
  shared tested ARGB extraction. Existing lookup math is unchanged.
- `include/lib/gliderenderer.h`, `src/lib/gliderenderer.cpp`,
  `src/lib/winapi/glide2x.cpp`: full table hex/hash/source for the first four
  distinct tables per Renderer; first eight distinct submitted fog states,
  three packed q samples each, indices/bytes/weights and CPU/uniform predictions.
  These are bounded captures, not frame logs. No unmaterialized guest return PC
  is read as a caller: translated CALL slots do not promise a stored return PC.
- `src/nfs3hp/web_video_modes.cpp`: read-only bounded context snapshot.
- `scripts/modern_fog_evidence.py`: checked native fog/HRZ/settings instructions
  and resource metadata; `scripts/analyze-fog-log.py`: independent node-search
  verifier, full-byte hash validation and explicit missing/corrupt-table handling.
- `tests/web_fog.cpp`, `tests/test_fog_log.py`: all nodes/midpoints and limits,
  reported q values with an explicitly synthetic table, screen-linear q versus
  wrong W/double-perspective math, ARGB normalization, On/Off/On snapshots,
  complete/missing/corrupt captures and C++-to-Python capture roundtrip.

Technical checks use the approved local tools, with no game main/browser. Tests
are numerical/state evidence, not visual validation or GPU output measurements.
All 60 CRT sites and Credits → More remain deferred, with existing diagnostics.

Results: Release compilation/linking pass; final Ninja check has no work.
**27 Python tests pass**, as do the fog probe, nine synthetic C++ capture samples
checked by the independent Python verifier, video/mode/config probes, controlled
storage/fullscreen/launcher tests and WASM runtime/package checks (972 assets,
478,688,189 asset bytes; no game main). The pinned PE verifier checks **51**
instruction boundaries plus eight fog call sites and six graphics bindings.
All four Hometown HRZ derivatives match original CD hashes.

The four GLES shader strings extracted read-only from the previous fog WASM and
this candidate are **byte-identical**. This rules out a changed shader formula in
the diagnostic build; it is not GPU execution or a visual-equivalence test.
HTTP streams of HTML, JS, WASM and data match candidate hashes and build/isolation/
no-store headers at port 8001. Prior fog/720 artifacts and Debug directories stay
intact. Ignored `local/fog-verification/source-state.json` records correspondence.
Existing fixture-writer ResourceWarnings and SDK memory-growth/bundle warnings
remain visible. No commit or push is made in this follow-up.

## Next manual sample: no complete race

1. Confirm the new build ID, 1280x720 and the current High settings. Use Hometown,
   the same daylight/weather and camera, stationary at the same start position.
2. Capture **Fog On** and **Fog Off**, both windowed or both fullscreen. Re-enter
   gameplay after the option change if needed; keep position/camera identical.
   Do not change density, view distance or other settings for visibility.
3. Download the **whole log**, including `[fog table]`, `[fog batch]`,
   `[fog sample]` and `[fog context]`. Return two comparable images, camera,
   day/weather and View Distance/Horizon settings. Report any unintended HUD,
   mirror or transparency tint. No completed race is needed.

After receiving it, run:

```sh
python3 -B scripts/analyze-fog-log.py /path/to/downloaded-browser-log.txt
```

The verifier rejects incomplete/hash-mismatched table records and compares each
captured CPU/uniform prediction with the independent node search. If a table
falls beyond the bounded capture budget, it reports missing evidence rather
than guessing. No browser execution is involved in this analysis.
