# Modern Glide3: translated textured-triangle gate

The historical immediate-submit design below is now extended by
[ordered batching inside the existing serialized lease](modern-glide3-high-quality-performance.md).
Its boundaries and exact GPU A/B evidence are documented separately.

Historical textured-fixture checkpoint. The [normal initialization gate](modern-glide3-normal-initialization.md) now completes real setvideomode, removes its fixture setup from the normal pattern, and verifies native presentation. The separate 29-sample fixture remains a regression.

Build **nfs-glide3-draw-20261030T002320Z** advances the isolated experiment from
context opening to GPU-checked textured triangles **through the actual translated
THRASH DLL**. It does not replace the functional driver or establish Windows
visual parity. All settings/resources/saves of the main game remain untouched.

## Preview and scope

- Textured vertical test:
  http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-draw-20261030T002320Z/index.html?mode=pattern
- Real normal initialization, stopping at the next unsupported request:
  http://127.0.0.1:8001/glide3-context-preview/nfs-glide3-draw-20261030T002320Z/index.html?mode=driver
- Previous context regression scenario: same page with ?mode=contracts.

Each page has one Start probe button and Download log. There is no game entry
or menu interaction. The patterned test reads owned offscreen FBOs; it does not
implement THRASH page flipping or promise a textured image on the page canvas.
The authoritative results are the named GPU readback records, not a screenshot.
No user intervention is needed to validate this technical gate.

The functional URL remains http://127.0.0.1:8001/nfs3hp.html with
**nfs3-modern-texture-clamp-20261029T025113Z**, including its existing 1280x720
mode. Its four artifact hashes are verified over HTTP after staging. The server
and its port were not replaced. Its X-NFS-Build-ID identifies that parent build;
the preview independently verifies its own metadata/JS/WASM/symbol fingerprints
and emits its visible ID from compiled C++.

## Native evidence and actual initialization boundary

The read-only Modern 1.3.0 DLL is unchanged: PE32, 69,120 bytes, SHA256
`f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`.
Native callsites and data are checked by Capstone tests before use. The
experimental image, namespace and generated C++ remain separate from Glide2.

Real Safari initialization now observes:

```text
DllMain ->1; THRASH_is ->95; THRASH_init ->1
THRASH_setstate(25,preview-window)
THRASH_setvideomode(index1,2 colors,1 aux)
  real640x480 context and VIEWPORT query
  grTexCombine: TMU0, LOCAL/ZERO RGB and alpha, no inversion
  grEnable(ALLOW_MIPMAP_DITHER)
  grCoordinateSpace(WINDOW)
  five grVertexLayout calls, offsets0/8/12/16/24
  local color/alpha combine; negative-area culling; bilinear filter
  chromakey OFF; alpha function GREATER
  grTexMipMapMode(TMU0,NEAREST,false)
  grChromakeyValue(0), retained while chromakey is OFF
  grDitherMode(4x4=2): explicit unsupported-subset fatal
  cleanup before fatal stop
```

Thus **THRASH_setvideomode still does not return success**. The next boundary
is not a missing function address: grDitherMode accepts DISABLE only, while the
real initialization requests4x4. Diagnostics preserve that distinction and the
actual arguments/translated stack. We do not silently accept or disable it.

The separate patterned scenario runs real DllMain/THRASH_init, then **explicit
fixture setup** opens a context with Z buffering, no dithering, no fog and one
texture level through typed Glide wrappers. It installs the exact native layout
and does not claim this fixture completes normal setvideomode. This separation
closes the requested vertical path without implementing unrelated effects or
pretending to satisfy the remaining normal initialization.

## Verified vertex contract

| Offset | Native/Glide3 field | Treatment |
| --- | --- | --- |
|0,4 | window X,Y floats | top-left logical pixels; GL Y conversion |
|8 | projected Z float | native triangle adapter adds exponent08000000, multiplying ordinary input Z by65536; accepted Glide Z0..65535 |
|12 | Q float | reciprocal W in WINDOW coordinates, finite and positive |
|16 | packed ARGB32 | decode A/R/G/B explicitly; never reuse Glide2 offsets |
|20 | color copy/unused input | native adapter duplicates color here; not an active attribute |
|24,28 | S/W,T/W | native adds04000000 to input Q bits and multiplies input UV by Q*256 |

Native THRASH_drawtri at600037a0 builds three32-byte temporary vertices before
calling its selected triangle pointer at60003892. In the tested path, real
THRASH_setstate(11,0) selects grDrawTriangle; this is checked against the bound
entry, not achieved by writing the function pointer. Native THRASH_clip and
THRASH_window select the clip rectangle and back buffer.

Glide drawtri receives three independent guest pointers, not a shared stride
argument. The layout model validates active parameters, alignment, overlap and
required extent. The pinned driver needs32 bytes. The GPU buffer is a separate,
explicit40-byte decoded float structure; byte order/normalization are tested.
Missing attributes, unmapped pointers, nonfinite coordinates, nonpositive Q and
out-of-subset depth are diagnostic failures, not substituted vertices.

For screen coordinate x,y and Q=q, the vertex shader emits clip position
`vec4(ndcXY, 2*Z/65535-1, 1)/q`. It supplies texture varying `ST/(256*q)`.
Perspective interpolation then gives `linear_screen(ST)/(256*linear_screen(q))`.
Iterated color is window-affine: output color/q, then multiply the interpolated
varying by gl_FragCoord.w. Default GLSL smooth color alone would incorrectly
make color perspective-correct. Both alternatives are distinguished by the
Q=(1,2,4) GPU samples below. This does not validate original subpixel edge rules.

## Supported state subset

All applicable fields must be explicitly set before drawing; there are no
invented initialization-success defaults. Unsupported setter parameters leave
the previous state intact and terminate with the named contract/arguments.

| Group | Implemented subset | Explicit limit |
| --- | --- | --- |
| Texture combine | TMU0 LOCAL texture RGB/alpha, no inversion | other functions/TMUs fail |
| Color/alpha combine | ITERATED local, or texture times iterated | constants/depth/other combinations fail |
| Layout/coordinates | XY,Z,Q,PARGB,ST0; WINDOW coordinates | clip-coordinate input/extra attributes fail |
| Depth | DISABLE/ZBUFFER; comparisons0..7; write mask | WBUFFER and bias other than0 fail |
| Blending | independent RGB/alpha factors ZERO,ONE,SRC_ALPHA,ONE_MINUS_SRC_ALPHA | other factors fail |
| Culling | signed window-area DISABLE/NEGATIVE/POSITIVE | GPU face culling disabled only because equivalent area rejection occurs before submission |
| Clipping | stored top-left rectangle, GL scissor per draw | out-of-target subset requests fail rather than normalize |
| Clear | clip, selected color target, enabled depth/write mask | alpha storage is the probe's RGBA8 target, not an emulated Glide alpha auxiliary surface |
| Sampling | point/bilinear; wrap/clamp independently for S/T | no atlas; no mirror/anisotropy |
| Mip state | DISABLE or NEAREST, no LOD blend, only a sole supplied level | no chain/minification policy beyond that sole level; no generated mipmaps |
| Other states | alpha test/reference; Fog OFF; chromakey OFF/key retained; dither OFF; zero LOD/depth bias | active fog/chromakey/dither and nonzero bias fail |
| Enable state | ALLOW_MIPMAP_DITHER stored | has no sampling effect with the only accepted one-level sources; no unimplemented feature is enabled |

Draws submit immediately with a copied state value. No pending CPU batch can
inherit a subsequent state/image change. Source bytes and vertices are copied
before guest memory can be reused. GL command ordering preserves preceding
draws when an image is replaced; there is no unconditional flush on upload.
The pipeline is separate from all Glide2 state and uses the previously verified
browser-main context owner. Game-worker integration is still not validated.

## Minimal upload and actual THRASH path

```text
known guest RGB565 pixels + real THRASH_talloc(2,2,format4,0,0)
  -> native format table maps4 to Glide RGB565(0x0a)
  -> grTexCalcMemRequired, TexMin/Max, real CRT descriptor allocation
THRASH_tupdate(descriptor,guest-pixels,NULL-palette)
  -> grTexDownloadMipMapLevelPartial(TMU0,start,LOD1,largeLOD1,
                                    aspect0,RGB565,BOTH,rows0..1)
  -> validated owned CPU decode -> actual WebGL RGBA8 texture
guest pixel bytes overwritten deliberately
THRASH_settexture(descriptor)
  -> grTexSource and actual texture-times-iterated combine calls
THRASH_drawtri(three guest input vertices)
  -> native Z/ST conversions -> grDrawTriangle -> WebGL2
  -> glReadPixels on the target FBO, compared to independent expected values
THRASH_treset -> frees native descriptors, resets native address cursor
  -> next real talloc/tupdate safely reuses the same virtual address
```

This crosses the exact translated DLL for allocation, upload, binding, clipping,
window selection, state selection, primitive dispatch, transformation, drawing
and reset. It is not a direct backend triangle presented as a THRASH test. The
fixture-only context/state setup is labeled separately in code and logs.

Only square RGB565, a single level, TMU0 and BOTH-mask whole-level row transfers
are implemented. Other formats/chains/partial rows are rejected explicitly.
The API has Partial in its name; this implementation does **not** claim arbitrary
partial-update coverage. Source memory/size, address alignment, pool bounds,
overflow and resident descriptor matching are checked. Failed transfers return
FALSE and keep prior pixels/reservations. Different-base overlapping aliases
are rejected in this subset; exact-start replacement is transactional.

The arena is byte-addressed, not an atlas or a guest-pointer allocator. Treset
frees native CPU descriptors but is not a Glide memory-release operation; raw
TMU images persist until overwrite or context teardown. Close/shutdown clears
the arena and deletes actual texture/program/VAO/VBO resources; the probe checks
their GL names are deleted. Context-loss retirement remains a separate,
non-recoverable diagnostic contract; no new recovery claim is made.

### Provisional policy is not a Modern Patch limit

16MiB is the configurable virtual TMU budget; the profile's256 value is the
**maximum texture edge**, not a limit of256 descriptor objects. The object map
has no fixed256-entry table. Actual memory/size consumers are:

- Native discovery60001995/199f computes the available range; grGet(MAX_TEXTURE_SIZE)
  is stored in the descriptor fields atfd24/fd30 exposed through THRASH_about.
- Native talloc60002569 calculates size, uses TexMin/Max and enforces its own
  2MiB-boundary allocation rule; treset60002742 resets its address cursor.
- TextureArena's temporary LOD0..8 calculation, upload validation, provider
  descriptor limit and GPU resource map currently agree with the profile.

Neither16MiB nor256 is a claimed DLL capability ceiling or measured VRAM. The
native tables contain larger LOD entries. Before real game integration, expand
the profile/sizing/upload/address contracts together for the formats and sizes
actually required by the Windows reference. Do not treat these probe limits as
permanent quality restrictions or silently resize larger inputs to fit them.

## Actual GPU results in Safari26.2

All **29 named samples** pass. Representative expected and observed RGBA:

| Test | Expected | GPU |
| --- | --- | --- |
| top-left / top-right texture orientation |255,0,0,255 /0,255,0,255 | exact |
| bottom-left / bottom-right |0,0,255,255 /255,255,255,255 | exact |
| texture times vertex tint |128,64,32,255 |128,64,32,255 |
| alpha128 over blue |128,128,255,128 |128,128,255,128 |
| alpha test below / above threshold | blue background / white alpha128 | exact |
| near red, farther green |255,0,0,255 |255,0,0,255 |
| depth writes disabled |0,255,0,255 |0,255,0,255 |
| masked-depth clear preserves old occluder |0,0,255,0 |0,0,255,0 |
| Q-varying perspective sample |0,0,255,255; affine UV would be red |0,0,255,255 |
| window-affine RGB despite varying Q |113,65,77,255 |113,65,77,255 |
| bilinear sample |128,129,129,255 |128,129,129,255 |
| clamp transition vs wrap | green vs red | exact |
| old draw after same-address image replacement | red | red |
| new image / reset reuse | white / green | exact |

Interior samples allow one byte rounding tolerance (two for bilinear); observed
values above equal their expected values. Coverage also includes culling both
orientations, clipping and clipped clears, sole-level NEAREST, unmapped and
misaligned inputs, real overlap/overflow rejection, and resource cleanup.
These are actual GPU reads rather than CPU-only predictions.

No game frame, page flipping, complete mode initialization, multisampling,
edge/subpixel rasterization parity, gamma, general alpha auxiliary buffers,
other texture formats or Windows screenshot equivalence is validated.

## Reproduction and files

Generation: build/modern-glide3-draw-generation-v2. Build:
build/modern-glide3-draw-wasm-v1, O2/g2,pthread/SIMD,SDL3,ASSERTIONS2,Werror.
The normal pthread+memory-growth compiler warning remains; no tuning is done.
Source/profile/generated hashes are checked; generated C++/JS/WASM are never
hand edited. The previous context and functional builds remain available.

```sh
local/modern-tools-py313/bin/python -B -m unittest discover -s tests -p 'test_*.py'
node scripts/check-modern-glide3-harness.cjs build/modern-glide3-draw-wasm-v1
python3 -B scripts/check-modern-glide3-preview.py --id nfs-glide3-draw-20261030T002320Z
```

Use the SDK environment for Node and the configured local cache/ports as in the
context report. The approved generator, experimental CMake and staging script
are used with a new ignored generation/preview directory. The staging manifest
records source, generation, archive and artifact fingerprints. No tool/dependency
was installed. The Safari checker operates only the isolated probe launcher;
its diagnostic DOM-click fallback does not certify native game input.

59 Python tests pass, including native draw-contract tests and pinned PE
instructions. Eight Node/WASM harness modes pass, two with expected fatal
boundaries. The existing Modern API, memory-protection and configuration probes
pass with unchanged shared source/archive hashes. Safari's three scenarios pass:
prior context regression, expected real Dither4x4 stop, and the29-sample DLL/GPU
pattern. No deferred CRT instruction was reached; none was removed or treated
as a NOP. No game, race or audible evaluation was performed.

New files: draw_contract.h,draw_pipeline.h,draw_api.h,draw_api_impl.h,draw_probe.h
under experiments/modern-glide3; tests/glide3_draw_contract.cpp; this report.
Updated: experimental loader_harness.cpp,webgl_device.h,contracts.json,preview.html;
scripts/glide3_harness.py,check-modern-glide3-preview.py; tests/test_modern_glide3.py;
documentation links in the context report, active-development and validation log.
Shared runtime/functional renderer/resources/persistence are unchanged. Existing
pending work is preserved without commit or push.

Evidence is ignored under local/glide3-feasibility/context/<build>-*.log/json,
including symbolized traces, and draw-results.json plus build/test summaries.

## Next minimum increment

Close the **reached grDitherMode(4x4) contract against the Windows reference's
actual destination precision**, including whether that wrapper applies it to
the selected framebuffer format. Do not add an aesthetically stronger Bayer
effect or declare an unsupported value successful just to advance. Then repeat
the normal mode initialization to expose the next real boundary; W-buffer,
gamma, fog and presentation remain separate unvalidated contracts. Preserve the
current vertical test as a regression throughout that work.

## Primary references

- [Glide3 types, enums and entry signatures](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/glide.h).
- [Window vs clip coordinate handling](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/gdraw.c),
  local blob8124a37e3d58e1437e5ae941d5835f124eadf08d; fxglide.h labels Z(ooz),W(oow).
- [Clear clipping and write-mask semantics](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/gglide.c).
- [Glide texture sizing and addressing](https://github.com/sezero/glide/blob/master/glide3x/h3/glide3/src/ditex.c).
- [Khronos gl_FragCoord semantics](https://registry.khronos.org/OpenGL-Refpages/es3.0/html/gl_FragCoord.xhtml).

API semantics and exact binary callsites establish the implemented subset;
synthetic GPU comparisons establish its technical results, not visual fidelity
to the Windows game. No external implementation is copied.
