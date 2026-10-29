# Hometown bridge: resource-to-draw investigation

**Deferred:** the user subsequently confirms View Distance Full corrects the
observed geometry problems, with only residual sign onset. This is scoped manual
evidence, not all-track/culling validation. Do not run the proposed reproduction
below or add more visibility instrumentation; retain this analysis for reference.

## New manual evidence and scope

Both user-supplied images are accessible and were inspected as local files:
`ChatGPT Image Oct 28, 2026 at 08_29_08 PM.png` and
`ChatGPT Image Oct 28, 2026 at 08_29_30 PM.png`. The second clearly shows a
sky-coloured wedge between the left hillside and the bridge; the first is
farther back. They are different positions, not a controlled pixel comparison.
The user separately reproduced the side-geometry problem at 4:3. Therefore
**widescreen is not necessary**. Do not request the previous aspect-ratio A/B
again. This does not prove that every camera/FOV path is correct.

The files shown in these captures belong to the earlier log segment, after
23:49, for which the original twelve native reports had stopped. No new log
from the continuing-diagnostics build has been supplied yet. The old snapshots
cannot establish the reference block, candidate LOD or View Distance at the gap.

This follow-up adds offline resource analysis and tests only. It does not edit
the engine, generator, shader, game resources, saved settings or generated C++.
It does not start a game/browser, add live instrumentation, rebuild or claim a
geometry correction. Current build remains
**nfs3-modern-bridge-diagnostics-20261029T001227Z** at
**http://127.0.0.1:8001/nfs3hp.html**.

## Resource facts, not screenshot identity

`scripts/frd_geometry.py` independently reads the FRD. Its layout is checked
against the actual Modern loader `sub_419c20`, including the repeated terrain
counts and flattened polygon-object groups. The external
[FRD format reference](https://github.com/AndyGura/nfs-resources-converter/blob/main/resources/NFS3.md)
was consulted as a layout guide; no converter implementation was copied,
installed or executed. Unknown object types/layouts fail explicitly.

The parser consumes the **entire 1,422,739-byte Hometown FRD**, including 120
blocks, 481 extra-object chunks and 559 texture descriptors. Every polygon
index, repeated count, object-group total and texture reference is checked.
There are **28,123 block quads**, including the lane/helper chunks, with maximum
block vertex index **464**. These are resource counts, not draw counts.

The staged file and the untouched CD reference are byte-identical, SHA-256
`53cdf71f6c8016c2cf3691d9f55d93892cbb43a7209659fde388d54a418ed6bf`.
This rules out a modified/truncated staged FRD and out-of-range source indices
in this file. It does not validate the runtime's decoded memory or index math.

The resource contains several bridge-like meshes. The report explicitly keeps
them as **candidates**, rather than assigning an ID from visual resemblance:

| Resource block | Fixed object group / object | Quads | Resource characteristics |
| --- | --- | --- | --- |
| 51 | 2 / 2 and 2 / 5 | 20 each | Two large arch-face meshes; texture descriptors 321/322. |
| 52 | 2 / 4 and 2 / 7 | 20 each | Related arch-face meshes, same descriptor pair. |
| 83 | 0 / 0 | 25 | Brick arch mesh around world (-251, 2, 522); descriptors 487, 501–504. |
| 87 | 0 / 0 | 25 | Related brick arch around (-70, -6, 510); same descriptor family. |

These are zero-based FRD block/group/object IDs. The exact visible bridge and
hillside polygon remain **unconfirmed** until the continuing trace identifies
the reference block and candidate state at the reported position. There is no
reliable exact block ID encoded in either screenshot.

## What the LOD geometry establishes

The native LOD table at 0x552e20 has rows `(1,0,150)`, `(2,2,100)`, `(3,4,50)`.
The first word selects the block's vertex partition; the second selects terrain
chunk pair 0/1, 2/3 or 4/5. `sub_41cdc0` then also processes fixed object chunks
7–10 through `sub_41b300`; they are not three replacement meshes of the bridge.
The fixed arch vertices examined here precede the low terrain partition, so a
low vertex count does not itself omit those object vertices.

For block 83, terrain low/mid/high pairs contain 20+2, 40+4 and 80+8 quads.
Object vertex 0 equals terrain vertex 150 exactly; object vertex 33 equals
terrain vertex 146. Terrain edges **146–148–150 exist in all three LODs**.
Some specific polygons touching those edges are:

| LOD | Terrain chunk / polygon | FRD byte offset | Indices |
| --- | --- | --- | --- |
| Low | 0 / 2, 0 / 3 | 0x12c388, 0x12c396 | 146,148,149,147 / 148,150,151,149 |
| Medium | 2 / 6, 2 / 7 | 0x12c504, 0x12c512 | 146,148,169,168 / 148,150,170,169 |
| High | 4 / 38, 4 / 39 | 0x12c93c, 0x12c94a | 146,148,212,211 / 148,150,213,212 |

The left end-face object quad 18 has indices **32,33,2,0**. Object vertex 32
shares X/Z with terrain 148 but is about 0.5964 native units lower. This is an
original coordinate relationship, not evidence of deformation by WebGL.

For block 87, the same three terrain pairs contain 20+2, 40+4 and 80+8 quads.
Object vertex 0 equals terrain 199, and object 33 equals terrain 197, but those
terrain vertices are used only in High. **Absence of the duplicate vertices
does not prove a hole**: a coarse triangle can pass through their positions.
The report therefore also measures the point-to-surface distance in terrain
blocks 86–88, checking both possible quad diagonals:

| Block 87 anchor | Low distance | Medium distance | High distance |
| --- | --- | --- | --- |
| Object vertex 0 | 0.63734 | 0.48613 | 0 |
| Object vertex 33 | 0.35477–0.45061 | 0.12997–0.15589 | 0 |

These are native Euclidean distances, not pixels or verified meters. They show
an original LOD-dependent contact difference at these anchors. They do **not**
establish an open seam along the whole surface, its visibility from this camera,
the selected LOD, or that this is the bridge in the screenshot. Do not fill the
gap, force High, change distances or declare an original asset defect from this.

## Narrowing the pipeline

| Stage | Current conclusion | Evidence still missing |
| --- | --- | --- |
| Original data | Staged file unchanged; valid source indices/counts. Candidate contacts can be addressed by block/chunk/polygon and exact byte offset. | Which candidate and contact line is actually visible. |
| Block selection / LOD | Live aggregates already distinguish list exclusion, distance, geometric bound rejection and selected/forced LOD transitions. Resource LOD changes can move a join. | The recent native window at the gap; global rejection totals alone cannot identify a missing quad. |
| Transformation / native clipping | `sub_41b300` reads the four signed 16-bit indices (all inspected source indices fit), resolves transformed vertices at 32-byte stride, tests common clip flags and projected orientation, then creates a command. | The actual transformed corners and rejection result for a specific join quad. Valid source indices do not validate the transform. |
| Commands → Glide | Accepted commands can be deferred/reordered; a pass-wide current block tag would misattribute later draws. | Command-address provenance through clipping and driver submission. |
| Glide → WebGL | The bridge stages three positions/depths per triangle and submits batch ranges. GL face culling is not enabled in the inspected path. | Whether the identified triangle reaches that range with the expected depth/alpha state. No GPU or final-pixel execution was performed. |

There is no new evidence for a texture-load or memory-exhaustion cause. Neither
is universally ruled out by source checks. No extra texture, depth or orientation
implementation is justified before correlating the missing piece.

## Exact next probe design, not additional generic instrumentation

After the existing trace identifies the bridge block/LOD, a bounded provenance
probe can answer **where that join disappears**. Its stable source key is
`(block, chunk, sourcePolygonByteOffset)`; the resource report already supplies
the keys and original corners. Observe only the contact quads and their immediate
neighbours, in a small number of automatically selected main-view passes.

At 0x41b354, ECX points to the loaded 14-byte quad. Recover its file offset
through the block/chunk/ordinal map; ECX is not itself a file offset. At
0x41b362 / 0x41b375 /
0x41b38c / 0x41b3ad the constructed command receives its four transformed corner
pointers. The common-clip rejection at 0x41b40b and orientation paths through
0x41b493 distinguish upstream rejection from accepted command construction.
A side map must carry that source key with the **native command address**, then
through any split/clipped commands. Do not store tags in guest memory or count
all surviving commands as visible triangles.

Driver submission and the Glide API need an explicit inherited source key;
neither texture ID nor the word at guest ESP is a unique polygon/return-PC trace.
The current translator does not consistently materialize return PCs in those
stack slots. The driver loads `grDrawTriangle` from 0xab46a8 into callback slots
at 0xaa5934 and calls through those callbacks; searching only direct calls to
the import slot incorrectly reports zero uses. Any future hook must follow the
actual callback dispatch, not synthesize a call-site identity.

Finally, retain the source key and submitted positions with the bridge's vertex
offset and WebGL batch range, plus existing depth/alpha state. That distinguishes
no command, command but no Glide triangle, or triangle submitted to WebGL. The
last case would still require a targeted draw-state/pixel investigation before
blaming the GPU. Fixed record limits must explicitly report overflow. This probe
is **not implemented in this follow-up**: selecting the candidate first avoids
instrumenting every stage, block and frame unnecessarily.

## Checks and one manual request

New files: `scripts/frd_geometry.py`, `scripts/inspect-frd-joins.py`,
`tests/test_frd_geometry.py`, this document. Documentation also updates the
previous bridge/manual/active-development notes. Four new technical tests cover
complete/truncated/trailing data, invalid counts/indices/nonfinite vertices,
surface distances including degenerate triangles, and the pinned original
Hometown LOD contacts. No game is run by these tests.
The full Python suite passes **36 tests**, including these four. Artifact hashes
match the previous candidate and HTTP confirms its build ID on port 8001.
No rebuild was needed because executable sources did not change. The existing
fixture-emitter ResourceWarning remains unrelated; no CRT semantics were changed.

Reproduce the resource report with system Python, without dependencies:

```sh
python3 -B scripts/inspect-frd-joins.py \
  local/web-data-modern/gamedata/tracks/trk000/tr00.frd \
  --original local/resource-audit-egqtxajs/original-cd-files/GAMEDATA/TRACKS/TRK000/TR00.FRD \
  --output local/bridge-resource-report.json
python3 -B -m unittest discover -s tests -p test_frd_geometry.py -v
```

Output must be a new ignored path; originals are read-only. Existing report is
`local/bridge-diagnostics/frd-joins-surfaces.json`.

**One manual reproduction only:** use the current continuing-diagnostics build
at port 8001 with the existing resolution/settings. Drive to the same bridge,
stop when the wedge is visible, and use ordinary **Download log**. Return that
log and confirm the wedge was present at download. Existing images suffice;
no new screenshot/video, 4:3 comparison, preference change, marker or full race
is required. The indispensable data is `[visibility recent]` from the bridge,
containing main-view reference block, effective setting/ranges and recent
per-block LOD/rejection transitions. This chooses the source contact to trace;
it is not itself per-triangle proof or a declaration of a fix.
