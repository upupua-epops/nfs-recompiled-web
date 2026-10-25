# Manual browser race validation

## Modern runtime and repeated-race session

On 2026-10-25 the user manually tested **nfs3-modern-perf-20261025T142100Z**
in **Safari 26.2**: the first race was completed correctly, a second race was
started and left running with the car stationary, and more than ten minutes
of stable execution were observed. The user reported no crash, hang or audible
problem in that session. Automation did not complete either race.

This applies only to the session and configurations actually tested. Car, course,
mode, lap count and audio settings were not supplied as separate manual metadata.
The listening report is a human observation, not an inference from audio counters.
It does not establish the camera sound, every PlaySoundA mode, all CRT paths,
other configurations, durable saves or indefinite repeated-session stability.

The supplied browser log is retained locally as evidence, not committed. The
source and artifact review before the checkpoint found matching build hashes
and no project source/header dependency newer than the compiled engine objects.
The tested artifacts were preserved without rebuilding them.

## Modern Patch milestone

On 2026-10-25 the user reported completing a full Modern Patch race without
problems in **Safari 26.2**, using **nfs3-modern-stack-fixed-20261025T132916Z**.
The user drove and completed this race manually; automation did not complete it.
This is the completed-race acceptance evidence for that build and tested run.

The report does not specify the manually selected car, track, mode, lap count or
audio settings. Do not substitute the earlier automated Corvette B / Hometown
stationary samples for that missing metadata, or generalize to other configurations.
The user's report is the manual observation; audio counters alone do not establish
audible correctness, and no separate detailed listening report was supplied.

At that validated checkpoint, the build has 60 fatal unsupported CRT instruction sites (LES, FNSAVE,
FRSTOR and INT 6) and PlaySoundA returns FALSE for sound requests. The successful
race does not establish compatibility of those unexercised paths. Other game
audio uses its existing backend. See [Modern race-loop diagnostics](modern-race-stack-diagnostics.md)
for the translation correction and the distinct partial automated observations.

## Original milestone (historical)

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
- Multiplayer and automatic race completion are out of scope. The original
  milestone predates the separate Modern validation documented above.

The development URL is always **http://127.0.0.1:8001/nfs3hp.html**. See
[web-port.md](web-port.md) for build/test instructions and
[performance-diagnostics.md](performance-diagnostics.md) for the historical
measurements leading to this build. Build IDs identify artifacts, not a promise
that a newly rebuilt binary has received the same manual validation.
