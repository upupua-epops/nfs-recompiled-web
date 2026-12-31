# Advanced local Custom Event

Open **Game Setup → Custom Event...** for the five local modes.
**One Player...** retains EA's original rules and menus. The IPX lobby has
its own Custom Event editor.

## Validation

Production incorporates adaptive graphics, projected LOD, and the Conversion
audio correction. During a race, Conversion shows runner-only positions and
the current police and runner markers. Team voice routing updates after a
conversion. Local Custom Tournament now retains EA's native
lap selection. The browser tests read 2, 4 and 8 in the running engine through
GO. The automated loading check retains each value across both rounds.

The natural Tournament test carried 30 and 25 points into the second circuit.
The natural Knockout test eliminated the human in third place and advanced the
round counter. The Knockout victory criterion was accepted by diagnostic
coverage. A natural local victory was outside those sessions. Hot Pursuit and
the focused IPX collision and audio checks retain their earlier acceptance.
[Functional closure](../local/custom-event-tournament-laps/INFORME.md) ·
[Natural races](../local/custom-event-series-one-lap/INFORME.md) ·
[Phase 4C](../local/vehicle-performance-phase4c/INFORME.md)

Safari r8 directly confirmed Knockout's 15-round Number presentation and input
lock. The five-mode and five-traffic menus, maximum 16-racer Knockout world,
Restart and native return to the original menu were also observed in r8.
The r8 maximum Knockout load used Hometown, two laps and Traffic Off to isolate
the previously observed loading abort. Rush Hour's 16-racer world count comes
from the earlier instrumented candidate, not this r8 Safari session.

The native Laps menu for both modes lists 2, 4 and 8. In the observed r8
Tournament, attempts to confirm 2 left 4 displayed, and the race and results
caption both used 4. The original One Player menu fixes the lap count. Candidate 8329 corrects
the corresponding behavior in the Custom Event selector.
The r8 Tournament configuration retained separate circuits for both rounds
and warned that Autocross lacked traffic routes. Quitting the first race
through EA's Race Results showed both drivers as Aborted with zero points
(`r8-tournament-native-quit-results.png`).

The 15-round/16-racer Knockout initial grid and the 16-racer Tournament first
round have separate world-load evidence below. Completing a short series does
not by itself validate a late-round transition with sixteen initial racers.

## Settings and limits

| Mode | AI opponents | Rounds | Traffic |
|---|---:|---:|---|
| Single Race | 0–15 | 1 | Five levels |
| Hot Pursuit | 0–15, subject to role rules | 1 | Five levels |
| Tournament | 1–15 | 2–15 | Five levels |
| Knockout | Automatic; one more racer than rounds | 1–15 | Five levels |
| Conversion | 1–15 | 1 | Five levels |

The mode selector displays all five choices at once. **Opponent Car... → Number**
shows both AI opponents and total racers. Knockout locks Number and derives its
starting grid from **Number of Rounds**: one eliminator per round, with up to 16
starting racers for 15 rounds.

Traffic choices are **Off (0)**, **Original (8)**, **Medium (16)**, **High (24)**
and **Rush Hour (40)**. The chosen level is retained across a series. A round
whose track lacks a traffic route runs Off; the menu shows how many rounds have
this restriction. Traffic compatibility is checked against the circuit EA is
preparing for each round, so a later compatible round uses the chosen level
again. The mixed-circuit transition still needs a naturally completed race
test. All nine current addon circuits omit traffic routes; the nine original
circuits retain their native traffic capability.

Local Hot Pursuit uses the existing expanded IPX police population policy. With
16 civilian racers, no human police and Rush Hour, the configured total is 16
racers + 20 AI police + 40 traffic cars = **76 vehicles**. Conversion keeps its
own initial police and reinforcement rules; it does not use the Hot Pursuit
population formula.

The local Start guard accepts zero AI rivals in Single Race. Tournament and
Conversion require at least one; Knockout derives at least one opponent from
its one-round minimum. Hot Pursuit permits zero AI rivals only for a civilian
player: the existing police policy then supplies eight AI interceptors. A
police player needs at least one civilian rival. The existing expanded pursuit
policy test passed with its `NFS_NETIPX17B` capacity profile, including the
16-runner/20-police/40-traffic bound. This source and policy check does not
replace a complete local pursuit outcome test.

In local Conversion, the original two-way draw still gives the human and an
AI rival one chance each to start as the police officer. For a larger AI grid,
the AI candidate is the last rival row: EA appends police rows immediately
after the contiguous runner rows. This preserves the native grid, participant
identity and Restart behavior, but does not give every AI rival an equal chance
to be the initial officer. IPX Conversion has a separate HOST draw across its
real participants and is unchanged by this local expansion.

Tournament keeps EA's top-eight points table; positions 9–16 receive zero
points. The point lookup checks the position before reading EA's eight-entry
table, so positions 9–16 do not read the following native data. This local
guard leaves the original modes' lookup unchanged. Custom Event extends the
round storage to 15 and bounds both original EA schedule lookups: race loading
and the separate Tournament track caption path use the configured circuit for
each local round. The original career
schedule, rewards, saves and records are outside this local context.
The translated result handlers use sixteen-word Tournament arrays at
`0x6fd40e`, `0x6fd42e` and `0x6fd44e`, and sixteen-word Knockout arrays at
`0x6fd3be` and `0x6fd3de`. The eight-entry points source at `0x454f10` was
the narrower lookup. This source audit supports the 16-racer result layout;
it does not prove a completed 16-racer championship.

## Evidence and present limits

The isolated Safari tests reached the race world with 16 racers and Rush Hour
in all five modes. Instrumented trial runs counted 56 vehicles in Single Race,
Tournament and Knockout; 76 in Hot Pursuit; and 61 in Conversion, including its
five native reinforcement police. The production-style candidate has
diagnostics disabled and no trial instrumentation. In r14, Safari selected
15 opponents and Rush Hour through EA's menus, then entered Hot Pursuit. A
read-only inspection of the running guest counted 76 registered cars and 20
police, confirming that the 40 selected traffic cars were actually created.
The native standings displayed 16 racers. See `r14-hot-15-attempt3.png`,
`r14-hot-16-rush.png` and `r14-hot-76-world.png`. Native Pause → Restart
returned to a new race with 16 displayed racers; Pause → Quit → Main Menu
returned to the original One Player setup. See `r14-hot-76-restarted.png` and
`r14-hot-76-quit-complete.png`. EA's registry counters still held 76 and 20
after returning to the menu, so those counters alone cannot establish that
all race resources were freed.
The original One Player route was then reopened from Game Setup; its native
Single Race selector and menu were still separate from Custom Event. See
`r14-original-single-opponent.png`.

The packaged client and rebuilt dedicated HOST were checked with a short IPX
race: Safari created the lobby, a separate WebKit browser joined, both became
Ready, and the creator's native Start reached the race world on both clients.
Both showed the two Corvette cars and the same Hometown race. This used a
temporary diagnostic relay solely to inspect room admission; the client and
HOST binaries were identical to the final package. Afterward the normal
relay, with diagnostics disabled, created and published a fresh native lobby
and LiveKit reported connected. The package integrity check covered 1,531
files. That earlier package was superseded. The later r10 candidate uses the same isolated port 8020.

Separate world tests observed 10 vehicles with Original and two racers, 24
with Medium and eight racers, and 32 with High and eight racers. High Restart
returned to the race world. An addon track without a traffic route ran with
eight racers and no traffic despite Original remaining selected. The original
Game Setup menu was reached after leaving Custom Event.

WebKit touch events opened the five-choice mode list and selected Conversion;
the same touch session selected Rush Hour and one opponent. At a 390-pixel
phone viewport all five mode entries remained visible and Conversion was
selectable. Keyboard navigation also reached Conversion with four spaced
Down presses followed by Enter; sending those presses without EA's menu
repeat interval only registered one selection change. These are browser
tests, not a physical Safari phone or Xbox controller test.

An idle two-racer, two-lap Autocross test did not produce a result after 4:18
of in-game time while the player remained at the start. A separate attempt to
drive The Room with ordinary keyboard inputs did not finish a lap. Neither
attempt demonstrates natural advancement to another round, and no result was
injected. Further series validation was subsequently removed from this Goal.
The idle Autocross screenshots were captured 250 s
apart while the game timer advanced 250.06 s (approximately 1.00× simulation
speed). This is a low-load timer check, not a frame-pacing or 76-vehicle
performance measurement.
An additional ordinary-keyboard Autocross run advanced the car with throttle
and steering, but it remained on lap 1 of 2 after 3:18 of game time; the car
ran into the canyon wall. Native Pause and Quit returned to the original menu.
This attempt therefore cannot establish a natural result or round transition.

The r14 production-style preview also loaded a one-round, two-racer Knockout
on Hometown with the native two-lap setting and Original traffic (eight cars).
The human remained stationary;
EA still showed lap 1 of 2 after 4:21.60 of race time while the AI rival
continued driving. `r14-knockout-2-start.png` and
`r14-knockout-idle-190.png` record the start and last observation. The test
ended through native Pause → Quit → Main Menu and returned to the original
One Player setup (`r14-knockout-exited-menu.png`). An idle human therefore
cannot serve as a natural championship-completion fixture. Knockout's winner,
elimination and subsequent-round transition remain unverified by a completed
local race; no result was manufactured.

A separate production-package Hot Pursuit/Rush Hour session with 15 AI rivals
reached the race world and stayed responsive for about two minutes. The native
race clock advanced from 0:04.26 to 2:03.89 between screenshots 119 s apart
(119.63 s of simulation, approximately 1.01×). A point sample from the isolated
WebKit process showed about 119% CPU and 2.8 GiB RSS in WebContent, plus about
12% CPU and 177 MiB RSS in its GPU process. These process figures include the
browser and the game, and do not establish a 76-vehicle frame-rate bound or
long-run memory stability. The r14 production-style package additionally
confirmed the 76-car and 20-police guest counters without adding
instrumentation. In a later stationary-player window, the native tick counter
rose from 3354 to 3936 over 10.03 seconds, or 58.03 ticks/s. This is a
single scene window; it does not establish the worst case with many police
near the player.

A second maximum Hot Pursuit/Rush Hour run measured 4,931 browser animation
intervals over the race observation window: p50 17 ms, p95 18 ms, p99 19 ms,
one interval above 33 ms, none above 66 ms, and a 40 ms maximum. The native
race clock advanced 82.19 s between screenshots 82 s apart. This is browser
`requestAnimationFrame` cadence, not a direct GPU swap measurement. A pause,
native Restart and the subsequent world at 0:02.09 succeeded. Quit through
EA's native confirmation returned to the original One Player Single Race menu.
WebContent RSS was about 2.41 GiB during the race and 2.49 GiB after returning
to the menu; this one session does not distinguish a retained browser/WASM
cache from a leak. The GPU process fell from about 176 to 142 MiB RSS.

The native Driving Assists menu was inspected for a built-in way to complete
these races without changing EA. It exposes Braking, Collision Recovery,
Traction, Best Line, Navigator and Pursuit, with no complete steering or
driving assistant. Those aids were not changed for this test.

These observations establish loading and initial population, not a completed
15-round championship. That checkpoint did not establish natural completion
of Tournament or Knockout, later-round transitions, full pursuit outcomes,
long-run frame pacing, or physical Xbox/mobile Safari navigation. Tournament
and Knockout completion are outside the current Goal at the user's request.
One repeated Safari test session saw an
isolated WASM bounds abort during Knockout loading; a fresh session entered the
same 16-racer setup successfully. Its cause has not been established.
This observation belongs to the earlier trial15 package, before r6 was built.
No stack trace or diagnostic event was retained for that abort, so it cannot
be attributed to a particular array, heap limit or menu hook. The r8
maximum Knockout load subsequently reached the 16-racer world and restarted
successfully in Safari; this single pass does not identify the earlier cause.
An additional isolated session showed the generic “The game stopped” screen
while scrolling the 15-opponent selector. A clean session traversed to 15,
confirmed the value, and loaded the maximum Hot Pursuit race. No exception
detail was captured for the earlier stop; it is retained as an unresolved
stability observation rather than attributed to the selector.

A later fresh Safari WebDriver session on this Mac remained on “Starting the
game” for over two minutes with a black canvas on the candidate. That attempt
activated Start via JavaScript `element.click()`, which does not provide a
trusted user gesture. A later native WebDriver element click blocked the
automation command itself. A further W3C pointer move/down/up on the ready
Start button likewise timed out after 35 seconds; a subsequent page read
timed out while the driver status endpoint remained ready. The automation
Safari process was closed afterward, and the preview service remained healthy.
These tests did not provide a usable independent game-start result.
Reloading and using a new loopback origin did not change that result. An isolated,
verified copy of the unchanged `e58f764` package on port 8018 also remained
on that screen for over two minutes in the same Safari session; its canvas
briefly displayed the Dolby splash before going black. Storage reported
`ready` in both cases. A short WebContent stack sample showed WASM atomic
waits, but did not identify a cause. This A/B observation does not establish
a Custom Event regression. A later visible Safari WebDriver session started r8,
entered the native menu and loaded the 16-racer Knockout world. The baseline
copy and its service were removed after the earlier test.

The subsequent candidate rebuilt the local Tournament point lookup and track
caption path. Its
generated PE translation contains the guarded reads at `0x4550b5` and
`0x446317`; the production-style WASM compiled
with diagnostics disabled. The service verified all 1,531 packaged files,
the served HTML returned HTTP 200 with COOP/COEP, and the relay and LiveKit
reported ready. Seven focused Python tests, eleven Custom Event room tests,
and the existing 16-entrant Conversion rules test passed. Natural Tournament
and Knockout completion was unverified at this historical checkpoint.
That candidate had build ID `nfs3-glide3-fullhd-ipx-main-20261229T082629Z`
and WASM SHA-256 `59f0ab6641bd0e868741c915e0b1a1ae17b9fa81f97236c3b460ea718e2ce2cb`.
Its game asset manifest, car catalogue and addon rewards match the prior
candidate byte for byte. The published `e58f764` package independently
verified all 1,530 of its files after this isolated rebuild.
Compared with the earlier candidate translation, only `nfs3hp.13.cpp` and
`nfs3hp.16.cpp` changed, plus their generation manifest; these are the two
bounded Tournament reads.
The superseded preview package and its main build were removed after the
new package and the published operative independently passed manifest checks.
On the external APFS volume that controlled deletion returned 948,840 KiB
(about 927 MiB) of free space; the cloned package data had shared blocks.

A later source audit found a mixed-circuit traffic defect in the local
championship path. EA builds the next Tournament or Knockout grid in
`sub_474ca0` before the hook at `0x4a36f8` activates its track. The traffic
pool check previously used `raceTrack`, which still described the previous
round. It now reads EA's current round counter and checks `model.rounds[current]`
before the grid is built. The selected traffic level itself is unchanged,
and the rule applies only while a local Custom Event is active. The source
trace confirms the call order; a naturally completed transition between a
traffic-compatible and an incompatible circuit remains to be observed.
The translated EA result handlers increment the Tournament round word at
`0x455129` (`0x6fd40c`) and the Knockout round word at `0x455200`
(`0x6fd3bc`). During the next load, EA calls its grid constructor at
`0x4a36f3`; `configureRace` follows at `0x4a36f8`. Both the traffic check
and `configureRace` now read the same native round word and index the same
`model.rounds` array. This removes the previous-track mismatch in the source
path, while the live mixed-route population remains unverified.

The corrected production-style r5 preview was available at
`http://127.0.0.1:8017/nfs3hp.html` (package
`local/custom-event-preview-final-r5`). The WASM SHA-256 is
`34e3d5ff6e67e3a30c910118a4f78471e5d9fa85d18a9bc1c340ec41ccf5a07a`.
Compilation with diagnostics disabled succeeded. Its package verification
passed all 1,531 files; the HTML and WASM returned HTTP 200 with the required
COOP/COEP headers and the WASM ETag matched that SHA-256. Four focused track
tests and eleven room tests passed. All game assets, car catalogue and rewards
match the previous package byte for byte. The preview service and LiveKit
reported ready. This build had not completed a natural Tournament or
Knockout; these checks are no longer in the current Goal.
After r5 passed its package check, the stopped r4 package was removed; the
external APFS volume regained 2,843,236 KiB (about 2.71 GiB) of free space.
The r5 package then passed the same 1,531-file check again. The lab's source,
build inputs and evidence were retained.

The screenshot review found that Knockout's Number widget had been hidden,
so its automatically calculated starting grid was not visible to players.
The next candidate keeps EA's Number row visible and enables only the choice
equal to the configured round count. `syncRounds` also restores that choice
on every menu frame. Thus a 15-round Knockout should display “15 Opponents /
16 Racers” while retaining the fixed grid. This requires direct browser
confirmation of appearance and input locking before acceptance. EA's native
arrow handler at `0x461357` reads the enabled-choice list and skips zero flags
at `0x4613a4`; the Knockout list exposes only its computed choice.

The superseded r6 preview was at `http://127.0.0.1:8017/nfs3hp.html` (package
`local/custom-event-preview-final-r6`). Its diagnostics-disabled WASM SHA-256
is `76de11764f4519e32d3b65df4ad52d62042e0ea42c3dd60ed7a3ffc42dc6c66e`.
Compilation, the 1,531-file package check, four track tests and eleven room
tests passed. The served WASM returned HTTP 200 and an ETag matching its
SHA-256; LiveKit reported ready. A comparison with the `e58f764` operative
found 207 of the 208 vehicle identity resources byte-identical. The only
difference was `nfs3.ini`: the candidate raises `OwnHeapLimitMb` from 64 to
80 MiB for the 16-racer Conversion load. The 51 addon car definitions, 38
replacement definitions, car catalogue, rewards and nine addon track records
remain unchanged. The operative itself was not modified.
The original `main.mnu`, `opponent.mnu`, `location.mnu`, `setup.mnu` and
`setux.mnu` in r6 are byte-identical to the operative copies. Between r5 and
r6, the asset tree and dedicated HOST binary are byte-identical; only the
rebuilt browser code and its generated transfer files changed.
The packaged `cstopp.mnu` contains both the native Number arrowtab and its
cascade, each bound to `cstopponents`. The translated EA arrow handler reads
the enabled-choice list at `0x4613a4`; its other list-navigation path checks
the same flags at `0x4640be`. The r6 hook exposes only the calculated
Knockout choice and restores that selection each frame. These checks establish
the packaged resource and native selection path, but do not replace a visual
browser check of the row and its locked behavior.
Inspection of the actual `cstopp.mnu` then found a layout defect: EA normally
overlays Opponent Skill and Number at y=173 because it hides one of them. The
r6 hook made Number visible while preserving that shared position, so the two
rows would overlap. r6 must not be used for visual acceptance.

An independent macOS WKWebView check used a nonpersistent data store, so it
could not access the real player profile. Its native mouse event activated
Start; the game reported `diagnosticsReady=1` and `intro=1` with no exceptional
message. The view reported `document.visibilityState=hidden`, however, and
the loading overlay still covered the canvas after 90 seconds. Its
`menuPresented` signal remained zero. The temporary view could therefore
not validate r6's Knockout row. This identifies a visibility limitation of
that isolated browser harness, not a demonstrated game or menu regression.
The installed Safari application initially reported its only window as hidden;
a later visible Safari WebDriver session provided direct r8 menu screenshots.

The r7 resource generator gives the five visible controls separate native
35-pixel rows: Opponent Skill at y=173, Number at 208, Traffic at 243, Car
Compare at 278 and Showcase at 313. The original widget types, labels,
`ypos` order, cascades and bottom navigation are retained. A focused resource
generation check against the operative `opponent.mnu` confirmed those five
distinct rows. The r7 preview was
`http://127.0.0.1:8019/nfs3hp.html` (package
`local/custom-event-preview-final-r7`). Its WASM SHA-256 is
`a2bd3faccc9062e8d5b95a76bb5487b2cbb057fee3e2cc20c02e33dd07c09685`,
and the preloaded data SHA-256 is
`0e09c0513b9ecdf0aefdc450d0518151761d129249b3eac74c0bca9609661029`.
All 1,531 package files passed verification, the served HTML and WASM returned
HTTP 200 with COOP/COEP, and LiveKit was ready. Four focused track tests and
eleven room-event tests passed. The embedded `cstopp.mnu`
bytes in `nfs3hp.data` match the corrected staged resource. Compared with
r6, this is the only changed game asset; the dedicated HOST is byte-identical.
Diagnostics remain disabled. At that checkpoint, interactive Safari confirmation
of the Number row and its Knockout lock was pending; championship completion
is now outside the current Goal.

A focused audit found that the unsupported-traffic notice and a configuration
error could both render at native coordinates (210, 403) in the editor. r8
gives the actionable error priority and suppresses only that informational
notice while an error is present. The client was rebuilt with a new build ID
and diagnostics disabled. The r8 preview was
`http://127.0.0.1:8020/nfs3hp.html` (package
`local/custom-event-preview-final-r8`). Its WASM SHA-256 is
`a541b5666f6ac03911537dc4c0eaae9e76f7efc1a97c728dce4f86dfc61f87b4`;
its preloaded data retains r7's SHA-256
`0e09c0513b9ecdf0aefdc450d0518151761d129249b3eac74c0bca9609661029`.
The dedicated HOST binary is byte-identical to r7. All 1,531 package files
verified; HTML and WASM returned HTTP 200 with COOP/COEP and the new build
ID, and LiveKit reported ready. Four focused track tests and eleven room
tests passed. A visible Safari session later entered the r8 native menu and
world. Completed Tournament and Knockout results remain unverified.
A direct comparison with the protected `e58f764` release manifest found every
common game asset byte-identical except `cstmain.mnu`, `nfs3.ini`, the derived
`asset-manifest.json` and the aggregate hash in `vehicle-addons.json`; r8 adds
only the separate `cstopp.mnu` menu. The `vehicle-addons.json` diff changes
only its `sha256` field because that digest includes `nfs3.ini`. The original
`main.mnu`, `opponent.mnu` and `car-catalogue.tsv`, plus the car resources,
are identical to the operative. The `nfs3.ini` diff is exactly
`OwnHeapLimitMb=64` to `OwnHeapLimitMb=80`.
After r8 passed package, HTTP and service checks, r7 was stopped and its
superseded package was removed. The external volume's reported free space
increased by 2,826,824 KiB (about 2.70 GiB). r8 then verified all 1,531 files
again and remained the sole listening Custom Event preview on port 8020.
After r7 passed package and HTTP verification, the stopped r5 package was
removed. The external volume regained 2,894,671,872 bytes (about 2.70 GiB).
The confirmed-overlap r6 service was then stopped and its package removed,
regaining another 2,894,680,064 bytes (about 2.70 GiB). At that point r7 was
the only active Custom Event preview; the retained lab source and screenshots
document the earlier candidates.
After that cleanup, `./service verify` passed all 1,530 files of the protected
`e58f764` macOS operative and all 1,368 files of the `c1f1dba` reversal.
`shasum -a 256 -c SHA256SUMS` passed for both corresponding private Linux
AMD64 Docker archives. Neither package was rebuilt or modified.

The relevant lab screenshots and logs are in `local/evidence/` within the
isolated checkout. They include `final-five-modes.png`,
`final-five-traffic-dropdown2.png`, `trial15-knockout-auto-number-stable.png`,
`trial15-fresh-knockout-result.png`, `trial15-hot-n16-rush-result.png`,
`trial15-tournament-n16-rush-result.png`, `trial15-n16-rush-result.png`,
`diag-ipx-n2-guest-world.png`, `diag-ipx-n2-host-after-enter.png`, and
`normal-webkit-lobby.png`. Touch and natural-result limits are illustrated by
`mobile-five-modes.png`, `mobile-five-traffic.png`,
`mobile-phone-five-modes.png`, `keyboard-five-modes-selected.png`,
`natural-autocross-idle-start.png`, and
`natural-autocross-idle-4.png`; `goal-autocross-accel30.png` and
`goal-autocross-exit.png` illustrate the later driving attempt. The maximum
Hot Pursuit observations are
`perf-hot-ready.png`, `perf-hot-world-0.png`, and `perf-hot-world-60.png`;
`hot-world-raf-zero.png`, `hot-world-raf-60.png`, `hot-pause-held.png`,
`hot-after-restart.png`, `after-hot-quit.png`, and
`original-oneplayer-opponent2.png` show the second run and the original menu;
`number-fifteen-closed.png` shows the selected maximum;
`perf-hot-number-selected.png` records the isolated stop.
`goal-new-after150.png` and `goal-baseline-safari-canvas.png` record the
later Safari startup comparison.
The filename `sortfix-conversion-n16-rush-world.png` is misleading: that image
and `sortfix-conversion-n16-rush-after-wait.png` still show EA's loading screen,
so neither proves entry into the race world. `conversion-n16-off-world.png`
does show the 16-racer Conversion world with Traffic Off. A separate
`conversion-n16-rush-repeat-after110.png` shows a generic game-stopped screen;
without a retained exception trace, its cause is undetermined. These images
must not be used as proof that the r8 candidate completes a maximum Conversion race.
Direct r8 Safari screenshots are `r8-five-modes.png`,
`r8-traffic-five-levels.png`, `r8-knockout-round-15.png`,
`r8-knockout-number-15.png`, `r8-knockout-number-list.png`,
`r8-knockout-number-locked.png`, `r8-knockout-max-world.png`,
`r8-knockout-restarted.png` and `r8-knockout-return-menu.png`.
Do not treat this ignored lab directory as a redistributable game asset.

## r9: valid opponent counts in the native selector

Safari reproduced an r8 mismatch: Tournament let the player select
`0 Opponents / 1 Racer`, then Race rejected it with “Select at least one
opponent” (`r8-tournament-zero-rejected.png`). r9 applies the same minimum in
the local Number dropdown and the Race handler. Tournament, Conversion and
human-interceptor Hot Pursuit require one opponent. Single Race and civilian
Hot Pursuit allow zero. Knockout still derives its starting grid from the
round count. The r9 Safari session selected zero in Single Race, switched to
Tournament and verified that the selection became one. Clicking the
disabled zero choice left the selection at one. Conversion also showed
zero disabled.

Production-style r9 is at `http://127.0.0.1:8020/nfs3hp.html`. The build ID is
`nfs3-glide3-fullhd-ipx-main-20261229T134909Z`. WASM SHA-256
`594ac70a948f72e4d70a37bce805d0d7f58be2902fb49edb4bc630c23139d21e`
matches the HTTP ETag. All 1,531 files passed verification. The data bundle,
private asset files and both dedicated HOST binaries are byte-identical to
r8. Diagnostics are off. Safari reached Game Setup and the r9 menus, and
LiveKit reported ready. Four track tests and eleven IPX room tests passed.

Starting Hometown with 15 AI opponents, a Class B Corvette and Rush Hour
reached the r9 Conversion race world at 0:05.37. The HUD showed 15 runners
and six police (the initial officer and five reinforcements). The clean
package carries no population probe. The earlier instrumented 61-vehicle
count remains the evidence for the configured population with traffic.

## Coverage against the requested acceptance

The screenshots above mostly come from instrumented trial builds. Among game
assets, r7 changed only the local Opponent Car menu resource relative to r6;
r8 then changed only the error-notice render path and build ID. A resource
comparison does not turn those older race observations into new r8 browser
tests.

| Requirement | Evidence available | Current conclusion |
|---|---|---|
| Five modes in one selector | `r8-five-modes.png` from visible Safari | All five options visible at once in r8. |
| Five traffic populations | Separate world counts for 0, 8, 16, 24 and 40 traffic cars; r8 displays the unsupported-round notice | Initial populations observed. |
| 16 racers in all five modes | Instrumented world screenshots/counts; r8 Knockout HUD says 16th of 16 | Initial worlds observed; complete maximum races not proven. |
| Knockout automatic, locked Number | r8 Number shows 15 Opponents / 16 Racers; alternative choices grey and selecting one leaves 15 | Direct Safari menu and input-lock check pass. |
| Hot Pursuit 76 vehicles | Instrumented count; r14 read-only guest registry counted 76 cars and 20 police; native Restart and menu exit | Initial population and short pacing observed; pursuit outcome and long-run stability pending. |
| Conversion at the maximum | Historical local 61-vehicle count; phase 4C documented IPX load, recovery, audio and native conversion results | Performance investigation closed on 8319. |
| Tournament/Knockout series | Natural Tournament points and second-round GO; natural elimination of the human in Knockout; diagnostic final-round checks; lap selector in 8329 | Accepted for this phase. No natural local Knockout victory observed. |
| Original One Player isolation | Original menu files match the operative; original settings observed after leaving Custom Event | Focal menu restoration observed; complete original career replay intentionally not repeated. |
| IPX regression | Two-browser short race with native Ready/Start and matching dedicated HOST in an earlier candidate | Focal N=2 world observed; r14 did not repeat a race after its local result-heading change. |
| Mouse, keyboard, touch, Xbox | Earlier mouse, keyboard and emulated touch menu checks | Physical Xbox and mobile Safari still pending. |
| Package and startup | r14 1,531-file verification, unchanged asset SHA-256, LiveKit ready; Safari reached the EA menus and local race worlds | Packaging, loopback service and interactive startup pass. |

## Implementation notes

The five-choice native menu is prepared by `scripts/custom_event_resources.py`.
Local choices, round mapping, snapshot restoration and traffic compatibility
are in `include/lib/custom_event.h`. The population hooks reuse the IPX pool
and police policy in `experiments/netipx1/server-1b/ipx17d_traffic_probe.h`;
the Conversion grid stays separate in
`experiments/modern-glide3/conversion_local_grid.h`. The 16-car grid and
native sorting guards apply only while the local Custom Event race is active.

At the 16-racer Conversion/Rush Hour limit, EA's prior 64 MiB heap became
fragmented while loading a 3.45 MiB resource. The candidate raises the EA
heap setting to 80 MiB and the guest mapping reservation to 112 MiB, retaining
32 MiB of mapping headroom. The dedicated relay's immutable input check must
recognize the same 80 MiB setting. This is a loading-capacity change, not a
physics or simulation change.

During packaging, an earlier test package rejected the 80 MiB heap because
the dedicated relay still checked for 64 MiB. A second package combined the
new client with an older HOST binary compiled for a 96 MiB guest mapping and
failed the mapping assertion. The final package uses the 80 MiB relay check
and a freshly rebuilt HOST with the same 112 MiB mapping as the client. The
failed package logs remain as regression evidence; those packages were
removed.


## Conversion grid, HUD and full police register

The local Custom Event grid uses the existing IPX compact placement when
there are 9–16 entrants and the normal EA grid through 8. Count the initial
Conversion officer as an entrant and keep the police spawn under EA's native
placement. Traffic and AI reinforcements do not count toward the grid switch.
The diagnostic Hometown runs recorded 7 distinct civilian slots at 8 entrants,
8 at 9, and 15 at 16. Starting from slot 9, the extra civilian positions used
the opposite lane of the corresponding original anchor. The shortest distance
between civilian centers at 16 was 8.0 m. The expanded grid records repeated
the same coordinates when EA placed the cars again. The raw data are
`grid-diag-8-native.json`, `grid-diag-9-native.json`, and
`grid-diag-16-native.json`.

At the 61-vehicle Conversion load, the old 32 MiB Glide virtual texture
interval was exhausted before THRASH loaded two HUD images. Both descriptors
had a zero image pointer. The candidate advertises a 48 MiB interval only
during local Custom Event Conversion. Texture storage is allocated by each
upload. The observed cursor reached 40,534,016 bytes with both HUD descriptors
populated. The missing round markers, radar and textured frames were not
missing original game assets.

The police ticket table follows the same Race Instruments visibility as the
minimap. Without the controls it uses the lower-left native viewport edge.
With controls visible it moves below the upper touch buttons. A car that
starts as a civilian keeps a usable native runner anchor after conversion,
even when its police anchor was never initialized. The diagnostic capture
trio `grid-diag-16-desktop.png`, `grid-diag-16-touch.png`, and
`grid-diag-16-desktop-restored.png` uses the same 1920×1080 canvas and the
same initially police driver. The first HUD correction had an additional
converted-driver case because its police viewport edge was zero.

With 16 entrants, an AI initial officer, five reinforcements and fourteen
converted AI runners, all 20 native police registration slots are occupied.
The original code recorded the human's ticket and dropped the role change.
`grid-diag-16-full-police-ticket.json` records the counters, role and actor
on either side of that valid native ticket. The fix retains the pending
ticket, uses the existing retirement routine, and reclaims a confirmed dormant
reinforcement slot. EA's idle parking assignment is action 2 plus lane parity.
The slot is reused only after detachment with no target or roadblock, and the
parking assignment is restored with the old row on Restart. The ticket issuer
remains eligible for the credit until the conversion commits. An intermediate
build that accepted only zero-filled assignment rows parked the
reinforcements but still failed to convert the human. The follow-up isolated
WebKit worker bounds exception is recorded in
`full-register-first-retirement-abort.json`. Its underlying callsite has not
been established. In the corrected diagnostic run, EA issued the last ticket
at tick 1097 and the human converted at tick 1106. The actor's pose, controller
identity and 0.240 m/s speed were preserved, the native register stayed at 20,
and EA reached its Police Win flow with 16 active police. The retired
reinforcement that issued the fine kept its credit. See
`grid-diag-16-full-police-ticket-parked-slot.json` and
`parked-slot-validation-after-ticket.png`. These were native ticket calls
through the existing diagnostic fixture, rather than natural tickets.

The production-style r10 package verified 1,531 files and reports LiveKit
ready. Client WASM SHA-256 is
`9814cd58c2c730decb2cabc82acac7e6f5fa004f7b6bc2deced940805e33d5f8`.
The asset bundle and dedicated HOST JS and WASM are byte-identical to r9. The
fixture remains in the isolated diagnostics build. The production HTML, JS
and WASM do not contain its entry point.

## Conversion performance after changing roles

A production-style r9/r10 Safari comparison in Hometown used Full HD, Rush
Hour, 61 registered vehicles and a stationary human runner. Interpolating the
same native tick ranges, ticks 450–800 ran at 0.685× real time in r9 and
0.620× in final r10. The measured windows overlap the countdown. Ticks
1450–1950 ran at 1.000× and 1.009× respectively. Both builds had a browser
animation callback p95 of 18 ms. The production measurements did not reach the
reported concentration of converted officers. Their raw summary is
`performance-conversion-61-summary.json`.

The isolated Safari diagnostic run kept the same 61 vehicles, Hometown,
Full HD and Rush Hour. The existing fixture issued native tickets to AI
runners only. The human remained stationary and unticketed. Fifteen officers
consist of the initial AI officer, five reinforcements and nine converted
runners. Fifteen officers reproduced a sustained slowdown across two windows.
At 3–5 officers within 70 m, the simulation ran at 0.385× and the native
swap-request counter advanced at 24.7/s. At eight officers within 70 m it ran
at 0.403× and 25.8 swap requests/s. Safari still scheduled about 60 animation
callbacks/s. The WebContent process used about 120% CPU during the first
15-officer window, with one thread sampled at 97.1%. System CPU was about
15–16% busy on 12 cores. The diagnostic counter measures swap requests,
rather than distinct visible frames on the display.
The retained `conversion-police-perf-b-webcontent.sample` shows the active
WebCore worker executing the WebAssembly game loop during that window;
several other workers are in `memoryAtomicWait32`. Spare machine cores do
not make EA's serialized world and draw submissions parallel automatically.

The number of officers alone does not explain the results. Six officers
ran at 1.043× and thirteen at 1.000× in the first trial. Sixteen officers
fell to 0.790× in a later window even though none was within 70 m. At the
15-officer stall, the timed world update averaged approximately 0.33–0.35
ms per update and the graphics counter recorded about 43,000 submitted
triangles per swap request. The stable six-officer windows ranged from
7,300 to about 12,200 triangles per request. The existing scheduler observer
reported approximately one second of native deadline debt in the stressed
windows. These observations show a saturated worker and more work per
rendered frame. They do not establish an exclusive GPU or AI bottleneck.
The original ticket cinematic was not part of these timed windows.

EA dispatches the native controllers sequentially from the world update.
Conversion changes the registered AI controller from the runner routine
at `0x409c00` to the police routine at `0x4032e0`, within the same
mutable guest world and execution context. Parallelizing those callbacks
would require an independent proof of ordering, collision, and random-state
equivalence. The current measurements do not justify such a change.

A native Restart reproduced the requested maximum with all 15 AI entrants as
police and the five original reinforcements still active. The fixture supplied
fourteen AI tickets. The player was the only runner and received no fixture
ticket. With 20 officers and 61 registered cars, the first two 15-second
windows ran at 0.287× and 0.278×, with 18.4 and 17.8 native swap requests/s.
The observed interval p95 was 67 ms in both windows. The first window measured
about 118% WebContent CPU, one thread at 97.1%, and 84% machine CPU idle. The
native world update still averaged approximately 0.33–0.40 ms while the
graphics counter recorded 58,000–60,000 triangles per request. See
`conversion-police-perf-all-20.json`, `conversion-police-perf-all-later-20.json`
and their screenshots.

The late mirror-off and restored windows both recovered to approximately
1.0× with the same 20 officers, after nearby police decreased to zero to two.
This change in the scene prevents attributing the improvement to the mirror
toggle. The officer count by itself is insufficient to predict the slowdown.

The restored-mirror window is a useful same-officer-count comparison with the
early crowded window: both had 20 officers and the mirror enabled, while the
number within 70 m fell from 3–5 to 0–1. Simulation rose from 0.287× to
1.012×. The renderer submitted about 57,955 versus 10,923 triangles per swap
and 6.96 versus 1.31 MB of vertices per swap. EA's measured world-update
wall time was about 0.400 versus 0.251 ms per update. These sampled values
strongly implicate scene-dependent immediate-mode draw and vertex work on
Safari's single saturated WASM/WebContent worker, rather than the number of
police AI controllers alone. The native draw and dispatch timers overlap, so
their totals must not be added. This remains an attribution, not proof of a
single exclusive bottleneck. Moving native police AI to other cores would
change serialized EA state, collision order and RNG; no such change was made.
No rendering quality or LOD was reduced in the candidate.

The stressed run's native conversion log identifies the fourteen converted
AI models, and EA's read-only catalogue cache maps those ordinals to actual
vehicle packages. FCE headers in the isolated private asset copy report:

| Native model | Vehicle | FCE triangles | Converted AI in this run |
|---:|---|---:|---:|
| 58 | `a045` Pursuit Charger R/T | 7,798 | 5 |
| 59 | EA `vcop` interceptor | 3,087 | 5 |
| 60 | `a048` Pursuit Countach | 3,151 | 4 |

The initial officer and five reinforcements are additional police actors.
The Charger has about 2.5 times the model triangles of `vcop`, so its presence
can materially raise close-range geometry work. FCE counts are source-model
sizes, not a prediction of submitted triangles per frame: visibility, mirrors,
clipping and EA's drawing path still determine the actual count. This check
did not alter or repack any private vehicle resource.

Representative five-second renderer buckets within the corresponding
15-second observation windows show why a draw-call-only change is unlikely
to address this case. The crowded bucket recorded 51,879 native
triangle calls, 694 GL draws and 581 batch state breaks per swap. The dispersed
bucket recorded 4,956 native triangle calls, 665 GL draws and 640 state breaks
per swap. Native triangle submissions changed by more than tenfold while GL
draw calls and state breaks stayed similar. The same buckets measured roughly
0.400 and 0.251 ms for EA's world-update scope per update. This narrows the
next investigation to vehicle geometry generation/translation and per-triangle
processing, rather than the count of WebGL draw calls, the number of active
police controllers, or global CPU saturation. These are workload correlations;
an image-equivalent A/B change is still required before accepting an
optimization. The original One Player mode cannot reproduce this 16-entrant
Conversion configuration, so the present data do not establish whether the
slowdown is newly introduced by Custom Event or inherent to the expanded
vehicle workload.

The crowded five-second bucket already recorded 5,395,126 GPU-state reuses
against 54,792 state applications. The dispersed bucket had *more* state
applications (221,623) while advancing normally. The existing Glide3 pipeline
therefore already avoids most redundant GL state establishment and batches
native primitives before GL calls; state churn is not a supported explanation
for this slowdown. Each `grDrawTriangle` still validates guest ranges, decodes
three vertices and submits them in EA order. Caching guest vertices across
calls would need proof against mutable guest memory, and parallelizing that
stream would need proof of identical draw order and VM ownership. Neither
contract was established by the measurements, so no speculative fast path was
added.

A separate Traffic Off run with the same 20 officers and 21 total cars still
advanced only 40 native ticks in the first 2.0 seconds after the AI conversions
(approximately 0.31× real time). It then advanced 37–38 ticks per following
2-second interval while two to four officers were near the human. See
`conversion-natural-player-ticket-off.json`. The traffic population therefore
does not explain the slowdown. The established cost-audit probe measured only
about 1.3–1.4% overhead from its observer in a synthetic render workload; it
cannot account for the roughly 3.5× variation between the two crowded-scene
windows. Restoring 1.0× from the measured 0.287× would require roughly 3.48×
throughput for that scene, far beyond removing the measured synthetic observer
overhead. No unmeasured renderer or AI optimization was accepted.

The existing [isolated real-THRASH benchmark](modern-glide3-dispatch-sampling.md)
measured approximately 0.70
microseconds per additional triangle with sampled Dispatch timing. At about
58,000 triangles per crowded presentation, that benchmark's per-triangle
work alone corresponds to roughly 41 ms of submission. This is a scale
comparison, not a race timing breakdown or proof of identical scene costs.
It explains why minor counter or state-check improvements cannot credibly
restore 64 simulation ticks per second. An exact-image, same-scene A/B would
be required to accept a faster renderer. Reducing vehicle detail, suppressing
actors or changing the serial EA world/AI order was not used.

### Focused per-triangle A/B after the 20-police observation

An isolated Safari harness replayed the same real translated THRASH path with
500 and 3,000 vehicle triangles plus 4,096 fixed track/mirror triangles per
frame. Each case made four rotated 48-frame measurements and checked the
entire 1280×720 RGBA image. This is a controlled rendering workload, **not** a
reproduction of the 20-police race scene. Its retained logs are
`local/evidence/ce-perf-baseline.log`, `ce-perf-lookup.log` and
`ce-perf-prodflags.log`.

| Harness variant | 500 vehicle triangles, median vehicle ms/frame | 3,000 vehicle triangles, median vehicle ms/frame | Full-image hashes |
|---|---:|---:|---|
| Existing renderer, diagnostic build | 0.2721 | 1.6338 | Equal |
| One texture-map lookup per triangle, diagnostic build | 0.2700 | 1.6348 | Equal |
| Existing renderer, `NFS_DIAGNOSTICS=0` | 0.2646 | 1.5938 | Equal |

The texture-lookup experiment did not improve the measured high-load path and
was reverted. Compiling diagnostics out reduced the 3,000-triangle interval by
about 2.4%, while the incremental cost between 500 and 3,000 triangles changed
only from about 0.545 to 0.532 microseconds per additional triangle. The
production flag therefore does not remove the per-triangle scaling seen in the
diagnostic scene. At 58,000 submissions, 0.532 microseconds is a rough 31 ms
scale comparison, not a measured race breakdown. The harness uses the existing
r4 core archive, real translated DLL and the current renderer source; its
geometry and scene are synthetic. A like-for-like production race observation
is still required before assigning a precise production slowdown.

During the late window, the human received one natural EA fine at tick 3542.
Both fine counters advanced and EA still reported a live runner. The
local Conversion role guard rejected native flag `0x07`, whereas the usual
human runner has `0x05`. Bit 1 is transient on the ticketed human.
`conversion-police-perf-all-rules.json` records the accepted native fine and
the rejecting guard. This is separate from the already diagnosed full
police-register issue. The follow-up candidate masks this specific bit for a
validated natural fine on the local human entrant and captures the normal
runner flags for Restart. The separate IPX path keeps its existing checks.

Two subsequent attempts with 20 police exposed a reproducible native pursuit
record overflow before the human's fine completed. The runner's pursuit record
at `0x56e590` reported 12 associated officers, but its officer array occupies
only `+0x30..+0x4f` (eight DWORDs). The extra four pointers overwrote EA's
ticket fields at `+0x50..+0x5f`; Safari then stopped its WASM worker with an
out-of-bounds indirect call. This occurred with both Rush Hour and Traffic Off,
so traffic population was not the trigger. `conversion-native-pursuit-overflow.json`
and the two `conversion-natural-player-ticket-*-abort` records contain the
read-only guest inspection and worker failures. The original association
routine `sub_4018b0` writes the officer pointer at `0x4019b1` without a count
check. The existing expanded Hot Pursuit guard did not cover local Conversion.

The r12 candidate checks the live target's native association count before
`sub_4018b0` writes it, and follows EA's existing early-return path once eight
slots are occupied. It changes no pursuit record or simulation state and only
applies while local Conversion is active. The diagnostic trace saw eight
officers following the sole remaining runner, with 20 police registered and no
worker abort. At native tick 2898 EA fined the human; both fine counters rose
from zero to one. At tick 2908 the same actor changed from model 6 to police
model 58 while retaining pose, speed and human controller. EA then ended the
race naturally at tick 2908 with `Conversion · Police win` because no runner
remained. The native result screenshot is
`conversion-natural-player-ticket-bound-result.png`; detailed counters and
logs are in `conversion-natural-player-ticket-bound.json`. The 14 prior AI
conversions in this run used the existing diagnostic ticket fixture. The human
fine was natural. This proves the specific human conversion failure is fixed
for this local 16-entrant scenario; it does not establish long-run performance
or IPX parity at 20 police.

The postgame heading originally still said `Hot Pursuit`, although the sheet
correctly said `Conversion`. EA's race-type text widget at `postgame` is linked
to its native mode list and ignores its static text pointer. The r14 candidate
temporarily supplies `Conversion` to that same widget and suspends its list
lookup while drawing a Conversion result, then restores both pointers. Normal
EA results keep their native linkage. `conversion-title-r13-result.png` shows
the old heading; `conversion-title-r14-result.png` shows the native-styled
`CONVERSION` heading. The visual check used three entrants and the existing
diagnostic native-fine fixture; it does not claim a natural finish.

The r14 production-style package at port 8020 verified 1,531 files and
reported LiveKit ready. It has diagnostics disabled, and its HTML, JS and
WASM contain no diagnostic fine entry point. The main data SHA-256 remains
`0e09c0513b9ecdf0aefdc450d0518151761d129249b3eac74c0bca9609661029`;
the dedicated HOST JS and WASM are byte-identical to r12. The client WASM
SHA-256 is
`9b4f6b7ec357022d9c517958f33ce91ccd78edd339ae23aebaa0ec063eebdf71`.
Safari loaded the r14 page through the isolated test-storage namespace,
enabled Start, and reached EA's Game Setup menu; see
`conversion-r14-safari-menu.png`. This is an initial-load check, not a
new race or a fresh IPX validation.
The rendering slowdown with a dense cluster of police remains open and is
not presented as corrected by r14.

The original Driving Assists menu was inspected in r14. It provides Braking,
Collision Recovery, Traction, Best Line, Navigator and Pursuit; it does not
offer a native autonomous driver. No pilot or synthetic race result was
introduced. No further Tournament or Knockout validation is planned for this
Goal; the remaining performance work concerns Conversion.
