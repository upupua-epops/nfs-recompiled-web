# First functional browser milestone

On 2026-10-24 the user reported completing a full original-game race without
problems in **Safari 26.2**, using **nfs3-perf-20261024T205132Z**. The user confirmed
that the first functional milestone was reached: selecting a car/course, racing
to completion and reaching the end of the acceptance flow with usable controls,
graphics, audio and simulation for that run.

**The complete race was driven and validated manually by the user.** Automation
only checked startup, menus, native input and short race/performance samples; it
did not complete a race. Compilation, Node runtime checks and loading a circuit
are supporting checks, not evidence of a completed race.

This validation applies only to the user's tested configuration and build in
Safari 26.2 on the development machine. It does not validate other cars, tracks,
modes, browsers, devices, repeated races or every graphics/audio setting. The
completion statement does not identify the exact manually tested car, course or
lap count. The earlier automated Corvette/Hometown/two-lap samples must not be
substituted for that missing manual test metadata.

## Observed transient issue

The user reports that activating **RACE** unexpectedly returned to selection
once. The behavior disappeared after reloading. Its cause is **not demonstrated**;
there is no basis to attribute it to caching, a particular resource error or a
specific engine path. Preserve this as an observation, not a diagnosed or fixed
bug. Reproduction should capture the build ID, selected car/course/mode, input
sequence, first error, phase changes and a downloaded log before reloading.

## Remaining limits

- Saves/settings are currently in MEMFS and are lost on reload; persistence has
  not been implemented.
- Original resources and the prepared asset bundle are local-only and excluded
  from Git. No original executable, archive, patch or generated JS/WASM/data
  artifact is part of this port change.
- The subsequent [manual log analysis](manual-log-analysis.md) classifies the
  observed file probes and explains the manual phase labels. Wider menu-path
  applicability remains open; a successful race does not make every failed open
  safe.
- Broader compatibility, long-session stability, mathematical physics precision
  and other race configurations remain outside the evidence of this one test.
- Modern Patch, multiplayer and automatic race completion are out of scope.

The development URL is always **http://127.0.0.1:8001/nfs3hp.html**. See
[web-port.md](web-port.md) for build/test instructions and
[performance-diagnostics.md](performance-diagnostics.md) for the historical
measurements leading to this build. Build IDs identify artifacts, not a promise
that a newly rebuilt binary has received the same manual validation.
