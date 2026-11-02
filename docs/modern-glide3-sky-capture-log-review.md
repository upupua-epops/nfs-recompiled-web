# Manual sky capture review: 162939Z

## Input and result

The user supplied
`nfs3-glide3-game-preview-20261031T162939Z-browser-log.txt`, SHA-256
`e1a8fdae0486b13e54f686c98df01500bf7017fbfe9bf963b36cb464520a7618`,
and `ChatGPT Image Oct 31, 2026 at 12_37_01 PM.png`.
Both are accessible. The screenshot shows the horizontal black band. The log's
embedded seed image independently shows it at HUD time 0:08.46; the screenshot
shows 0:07.85, so these are not asserted to be the same frame.

The capture request was at 16:34:13.126Z and completed at 16:34:13.194Z. Its
actual result was **no selected points, no recorded frame, zero draws/events,
two seed readbacks**. The old `complete:true` describes successful completion
of the detector, not a complete draw trace. The analyzer now explicitly rejects
that interpretation for old logs too.

The virtual/backing size was 640x480, CSS 960x720, DPR 2. Seed source and default
buffer have the same raw RGBA FNV hash `b27d4fa1`. This is bounded evidence of
agreement for that seed, not a full later frame/compositor equivalence proof.
No subsequent source/default comparison exists in this capture.

## Demonstrated diagnostic defect

The detector only tested raw RGB <=3. It counted a black fraction of
0.010423177083333334 (3,202 pixels) and found no sufficiently large component.
However, the exported seed PNG contains transparent black in the band: for
example PNG pixels (100,90), (320,100) and (500,90) decode to RGBA 0,0,0,0.
The complete PNG contains 45,101 zero-alpha pixels and 48,386 RGB-black pixels.
Seed and default PNGs are identical.

The diagnostic exported raw WebGL RGBA through Canvas2D `putImageData` and
`toDataURL`. Canvas2D's premultiplied representation loses hidden RGB when alpha
is zero. Consequently the old PNG is **not lossless evidence of the raw RGB**
in that band. Its transparent pixels must not be interpreted as an opaque black
GPU source. The disagreement between raw detection and PNG is real, not evidence
that the user captured the wrong scene.

This establishes a capture failure and narrows the next question to raw RGB,
alpha and publication/composition. It does **not** yet establish why the game
band appears black, which operation produced its alpha, or whether the sky was
covered correctly. No special alpha write, clear or presentation workaround is
justified by this log alone.

## Context path and remaining hypotheses

The standalone probes explicitly request an opaque WebGL context. The integrated
preview borrows SDL's independently created context. SDL 3.4.2 defaults
`gl_config.alpha_size` to 8 (`SDL_video.c:4957`), and its Emscripten backend
requests alpha when that size is positive (`SDL_emscriptenopengles.c:92`).
Our window setup requests GLES profile/version but does not override that alpha
size. This is a concrete difference to inspect, not proof of actual attributes
from the old log; it recorded none. Earlier text logs saying “opaque canvas”
must not be treated as a measurement of the borrowed context's attributes.

Emscripten's OFFSCREEN_FRAMEBUFFER route also inserts its own default FBO and
final publication copy. The capture sees the actual WebGL calls, including that
SDK copy. A source recorded at the physical-default copy boundary can therefore
be the SDK intermediary, rather than THRASH's front FBO. Native copy events and
their FBO identities must be traced before assigning the first loss stage.

Remaining alternatives are: correct sky RGB with alpha/composition failure;
missing or rejected sky coverage; another operation changing color/alpha; and a
publication transition. The current seed cannot distinguish these. The prior
three nonblack triangle replays still only exclude conversion failures at those
three samples. Other visual defects remain separate. No timing reanalysis was
performed.

## Bounded diagnostic correction

New build: **nfs3-glide3-game-preview-20261031T164332Z**.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261031T164332Z/nfs3hp.html>

- Keep RGB-black selection first; if it fails, locate a bounded **zero-alpha**
  horizontal component in the actual image. The criterion is recorded. This is
  a candidate, not a prediction of browser composition or an assumed sky point.
- Export an explicitly opaque **diagnostic RGB PNG**, preserving hidden raw RGB.
  This modifies only the copied evidence array, never a GPU/game pixel. Keep raw
  RGBA hashes, zero/nonopaque populations, and selected seed/final RGBA samples.
- Record actual `getContextAttributes()` once during opt-in capture. Compare
  source/default alpha independently of RGB. Preserve raw alpha and RGB as
  separate predicates when checking whether a candidate persists.
- Version evidence as 2. Expose `traceRecorded`; no-candidate completion is no
  longer a complete frame. Offline analysis retains both RGB-overwrite and
  alpha-becomes-zero events. No browser/CSS composition result is fabricated.
- Keep existing event/query/storage budgets, GPU-only per-operation history,
  deferred query results, state restoration and Download log export. No normal
  renderer, shader, timer, context lease or synchronization contract changed.

Changed sources: `frame_capture.js`, `frame_capture_probe.html`, the capture
analyzer/check script, and CPU/launcher tests. Documentation records this result.
Game resources and generated C++ are unchanged.

## Technical verification and next user evidence

83 Python/native tests and the temporary-launcher Node regression pass.
Safari probe **nfs-glide3-frame-capture-alpha-20261031T164400Z** retains the prior
18-event/24-point-probe history checks and adds the exact diagnostic failure
class: a bright RGB region with zero alpha. It automatically selects that region,
records all three source points as **64,128,191,0**, exports a PNG that round-trips
as **64,128,191,255**, and retains the original zero-alpha population of 2,280.
The opaque probe canvas reads **64,128,191,255**, with zero RGB differences and
2,280 alpha differences. Four readbacks suffice. This is a **synthetic** test of
the capture and publication distinction, not a game-frame or SDL-alpha result.
The offline analyzer also processes the new evidence end to end.

No engine visual fix has been applied. The necessary remaining evidence is one
actual draw interval at the band. In the new preview, start a race manually,
click **Capture sky frame** while the band is visible, wait for the result and
use **Download log**. Send partial/no-candidate output as-is if encountered.
No complete race, stopwatch, marker, coordinates or console is required.

The main URL, real saves and prior previews remain intact. No commit or push.

Final artifact checks match five preview digests and 289 source fingerprints,
with HTTP length/isolation/HTML checks on port8001. Against162939Z the only
changed fingerprinted game source is `frame_capture.js`; the packed data are
byte-identical. The main build's four artifact hashes still match its manifest.
The game preview was not launched or visually validated in this increment;
Safari execution was limited to the isolated synthetic capture probe.
