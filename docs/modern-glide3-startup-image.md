# Startup image diagnosis: MAD introduction and first menu boundary

**Follow-up:** [ARGB4444 support](modern-glide3-argb4444.md) resolves the
single-level format12 boundary documented below. Build
**nfs3-glide3-game-preview-20261030T230350Z** reaches visible Game Setup after
natural movie completion, with overlay/trailing artifacts and manual interaction
validation pending. The diagnosis below retains its original evidence.

## Conclusion

**The 15-second black observation did not establish a persistent black-screen
failure.** The unmodified affected preview,
**nfs3-glide3-game-preview-20261030T111308Z**, displays a recognizable **Dolby
Surround introduction at eight seconds** in Safari26.2. Only Start game was
clicked. No graphics correction, option change, Escape, menu navigation or
forced drawing was needed to obtain this image.

Longer automatic observation establishes continued MAD decoding, presentation
and completion of the introduction. The first demonstrated failure preventing
the next image is later, during menu texture upload/binding. No LFB correction
is justified by the current evidence. A dark capture during the introduction
is compatible with dark movie frames/transitions; exact fidelity of that
particular 15-second frame to Windows is not established.

Diagnostic preview **nfs3-glide3-game-preview-20261030T120218Z**:
http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-game-preview-20261030T120218Z/nfs3hp.html

The current functional `/nfs3hp.html` remains
**nfs3-modern-texture-clamp-20261029T025113Z**. Preview files, module state and
temporary MEMFS are separate. No user IndexedDB restoration/mount/write occurs.

## Observed phase and progression

The real call chain at a movie surface lock is:

`NFS sub_4730d0 → sub_4960e0 → sub_4961ab → sub_495bc0 → sub_495920 →
sub_4df2b0 → sub_4ead20 → sub_4eada0 → sub_517920 → sub_517890 →
THRASH_lockwindow`.

The pinned Modern executable checks MADk/MADe tags in sub_495bc0, invokes the
native MAD decoder sub_4f3560/sub_4f3600 and queues decoded movie buffers.
sub_495920 schedules those buffers and calls sub_4df2b0 to display them.
These identifications were checked against original instructions and the
symbolized live stack, not inferred just from activity counters.

The movie is `fedata/movies/titleav.mad`, **15,506,568 bytes**, read successfully.
Its decoded dimensions are **320×240**. The native movie state selects software
conversion mode2 and scaleMode1 for the 640×480 destination. Observed presented
frame counts progress0 →75 →150 →226 →301 in about20 seconds, with a queue of
six frames, changing source pointers/hashes and further file reads. An initial
55-second observation did not show a stalled decoder or wait/error loop.

The longer run, requested for up to180 seconds, stops at the explicit next
boundary after about101 seconds: the full movie is read in1893 ReadFile calls
and closed; setup.mnu/main.mnu and other menu resources are then loaded.
File loading is not proof that a menu was drawn or navigated. Loading credits.mnu
as part of normal startup does not investigate or exercise Credits → More.

## Pixel route and first nonblack evidence

| Stage | Actual contract/evidence |
| --- | --- |
| File → decode | Real MAD reads succeed; bounded compressed-byte samples and decoded-buffer samples/hashes change. Nonzero YUV bytes alone are not treated as visible RGB. |
| Queue → native conversion | The actual sub_4fdc90 receives source pointer,320×240, scale1, x/y0,16-bit destination and valid clip bounds0,0,640,480. Scoped entry/exit diagnostics retain its real return and destination hash. |
| Destination guest memory | Native conversion writes the pointer returned by THRASH_lockwindow. The first measured nonblack RGB565 surface appears about2.2 seconds into the movie:36,413 nonblack words, FNV-1a hash0xd4b81a35 over614,400 guest bytes. Earlier surfaces are truly black (hash0xbae41dc5). |
| THRASH lock record |24 bytes: pointer+0, pitch+4=1280, format+8=4 (THRASH RGB565), dimensions+12/+16=640/480, buffer+20=0 for the movie. This is distinct from the20-byte Glide LfbInfo and its format enum0. |
| Glide locks | Native controller acquires READ0 and WRITE1 on front buffer0, ANY format255 resolves to RGB565, upper-left origin0, pixelPipeline FALSE. Both locks expose the same mapped guest storage until final unlock. |
| WRITE unlock → GPU | First changed word at(4,0) decodes to RGBA(0,8,8,255); destination FBO readback is exactly(0,8,8,255). Full native/guest hashes identify the data; GPU checks are bounded pixel samples, not claimed full-image hashes. |
| Front publication → canvas | At that same coordinate, the canvas read is exactly(0,8,8,255), GL error0. Front writes publish directly; a native pageflip is not required to manufacture a movie triangle. Initialization pageflips separately swap the back/front targets. |
| Visible result | Original affected build at eight seconds visibly shows Dolby Surround. No pending CPU batch, texture triangle or resource injection was required. |

Later scoped native samples also show the conversion destination changing:
around10 seconds,27,765 nonzero bytes/hash0xcb82f9c2; around15 seconds, only922
nonzero bytes/hash0x313c3fac; around20 seconds,90,537 nonzero bytes/hash0x807aa341.
These support real changing/dark content, not an assertion that every source
frame is black. Hashes identify particular captures, not universal frame numbers
or Windows-equivalent colors. Timing is observational, never a simulation change.

Pointers, pitch, origin, native format and front-buffer choice remain consistent
in these samples. No lost conversion/upload/presentation was demonstrated for
the observed movie pixels. This does not prove full pixel identity for every
movie frame, correct audible output or general Windows graphical parity.

## Comparison and isolated technical tests

The functional Glide2 route uses the same Modern executable's MAD decode and
conversion routines. Its established lock-record RGB565 convention is the same;
only the translated controller and backend surface implementation differ. No
functional-route context, state, resource or saved setting was loaded into the
experiment. This comparison is native-code/contract evidence, not a new manual
visual comparison against the functional route or Windows.

New `scripts/generate-mad-blit-probe.py` generates **781 instructions in seven
native conversion routines** from the hash-verified executable, into ignored
output. It can also extract the corresponding already-generated baseline
translation for comparison. Both variants generate nonblack pixels with the
same synthetic packed source, return0 and pop12 guest stack bytes. Their
recorded nonblack count and first pixel agree. The fixture executes neither
game main nor graphics; it is not an independent color-fidelity oracle. The
unreached4f90e0 branch is an explicit fatal test boundary, not a runtime stub.

The real-game diagnostic additionally crosses the actual THRASH DLL, guest
surface conversion, WRITE unlock, GPU storage and front publication. Existing
synthetic THRASH LFB tests remain separate and still verify known color/depth/
alpha/orientation/lifetime cases. No new drawing contract was implemented.

## Bounded diagnostics and source correspondence

- `startup_image_trace.h`: selected actual file API calls, capped file events,
  first surface caller stacks and at most16 five-second movie state samples per
  lock/unlock path. Movie/menu events have a budget separate from generic
  resource probes, so car metadata enumeration cannot consume their allowance.
- `movie_blit_trace.h`: read-only scoped observer on the actual native blit,
  first three then five-second snapshots capped16; copies no guest state back.
- `prepare-glide3-game-preview.py`: inserts that observer reproducibly at the
  verified function entry and updates the derived source manifest. It rejects
  missing/duplicate signatures. No generated C++ was edited manually.
- `lfb_surface.h`: hashes within the existing guest conversion pass, first
  eight reports plus first nonblack event; up to one additional full hash on
  that transition. GPU samples reuse the first changed coordinate. Diagnostic
  framebuffer bindings and viewport are restored.
- `webgl_device.h`: opt-in preview samples distinguish FBO and canvas; normal
  probes/main behavior keep the diagnostic switch disabled.
- `draw_api_impl.h`: bounded rejected-upload arguments and TexInfo at binding,
  preserving actual FALSE/fatal results. No unsupported case is promoted.
- `check-glide3-game-preview.py`: bounded initial prefix,512 selected milestone
  records and the recent ring. Captures from different runs have explicit
  suffixes. Longer passive observation is supported without any game input.

The initial55-second capture had only the prefix/recent windows: its missing
middle could hide the first nonblack event. That was a capture limitation, not
evidence of zero writes for the whole session. Selected milestones now survive
ring turnover. An earlier progress label used the native height/width field
order; the final diagnostic prints width320,height240, confirmed by the direct
native call observer. Neither correction changes the game.

Current game generationv5 is a derived copy of the verified game translation,
with constructor adaptation and the scoped observer. Driver generationv4 and
all original binaries/resources are unchanged. The executable SHA-256 remains
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`;
the controller remains the pinned Modern Glide3x1.3.0 binary. Output/staging is
separate and immutable by build ID. The served functional artifacts are checked
independently, without running or rebuilding that route.

## Validation scope and remaining work

67 Python tests pass, including adapter rejection/one-insertion checks, pinned
native fixture generation, identity and overwrite refusal. Eight Node/WASM
controller cases, COM initialization, real guest threads/FS+4/TLS, Modern API,
memory-protection and config probes pass. Native MAD conversion is tested both
with all relevant flags retained and with the baseline compiled translation.
GPU regressions retain normal RGB56540, ARGB1555-suite29, fog15, historical
fixture29 and LFB/depth/context-lifecycle tests. These remain technical evidence,
not a race/audio/Windows fidelity validation.

No screenshot loop or automated input was used. One new screenshot of the
original affected build at eight seconds establishes recognizable introduction
output. Other sessions collect logs only. No options, menus or races were
entered manually or automatically. No main URL, persistent saves, texture
packages, draw distances, CRT, physics, clock, FPS or audio behavior is changed.
No commit, push, tool installation or speculative renderer fix is made.

## First demonstrated next-image failure: ARGB4444 menu upload

The final passive replay closes the full movie at12:08:52.679 and records:

```text
grTexDownloadMipMapLevelPartial:
 TMU=0 start=0 lod=8 large=8 aspect=0 format=12 mask=3
 guestData=0x30bdc10 firstRow=0 lastRow=255
 descriptorSupported=0 -> FALSE, no upload

grTexSource:
 TMU=0 start=0 mask=3 info=0x1120308
 small=8 large=8 aspect=0 format=12 data=0x30bdb50
 -> explicit fatal unsupported/missing texture boundary
```

The released Glide3 header identifies **format12 (0xc) as ARGB4444**. The
controller's own format lookup at native60010104 maps THRASH format7 to12.
Other rejected captures include32×32 ARGB4444 images. The first case is a
**square256×256, single-level, full-row upload**: it does not require new large
texture limits, partial rows, rectangular addressing or mip chains to explain
this rejection. Current supported upload formats remain RGB56510 and
ARGB155511. Size-query support is not texture upload support.

Native600026ab calls grTexDownloadMipMapLevelPartial; the next instruction at
600026b1 compares descriptor metadata rather than testing EAX. The translated
DLL therefore continues after the backend's legitimate FALSE and eventually
tries to bind the missing ARGB4444 image. This is an observed ignored failure,
not a successful upload. No return has been changed to force progress.

The fatal stack is `NFS sub_431900 → THRASH_setstate/sub_1002ab0 →
THRASH_settexture/sub_1002780 → grTexSource`. Image preparation, not movie
decoding or LFB publication, is the first **demonstrated next-screen boundary**.
Menu resources load, but no rendered or interactive menu is validated.

Next minimum: implement and independently GPU-test this actual ARGB4444
single-level contract through THRASH_talloc(format7) → tupdate → settexture →
draw → presentation, including four-bit alpha/test/blend/depth, then retry the
automatic transition. Do not implement unrelated formats/mips preemptively.
No further manual reproduction, markers or complete race is needed now.
