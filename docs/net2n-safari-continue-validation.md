# NET-2N — Safari acceptance of NET-2M Continue

## Conclusion and scope

**NET-2M pause/resume is functionally validated for this two-Safari session.**
The user confirms race operation, Escape, the original pause menu and Continue.
The logs independently demonstrate **two bilateral Continue cycles**: original
EA9 and1 request/reply callbacks, ACK consumption and native returns, native
pause clearing, then renewed world/HUD time and presentation on both machines.
This closes the specific NET-2L Continue retention failure.

Later endpoint divergence follows stream closure and client race teardown.
The exact later menu choice is not captured; neither intentional exit nor a
new defect is asserted. Host-only returns after losing its peer are not further
bilateral validations. This work changes documentation only; no production,
build, policy, protocol, storage or artifact is modified or executed.

## Inputs, roles and method

Both logs identify `nfs3-net2m-continue-preview-20261110T220353Z`, schema3,
policy `audited-startup-runtime8-continue-v3`.

| Supplied file | Connected-race role | Bytes / lines | SHA-256 |
| --- | --- | --- | --- |
| `nfs3-net2m-continue-preview-20261110T220353Z-browser-log.txt` | CLIENT, native `hostRole=0`, stream4 | 3,823,340 /1,247 | `c9693b2ba130fb1303117c28ee31e841d8436f1c8853d3339aca05e355a768a9` |
| `nfs3-net2m-continue-preview-20261110T220353Z-browser-log-2.txt` | HOST, native `hostRole=1`, accepted stream65536 | 3,905,216 /1,213 | `9d24bb08b0e46aa77ab394d01df62e9d9b3703655b28aebaf707ed47065498fb` |

Roles come from native observations while connected, not filenames or a later
reset of the client's host flag. Both complete files were parsed. Console and
periodic histories were deduplicated by event sequence: CLIENT1–166 and
HOST1–307 are recovered without gaps. Barrier, transition and pause channels
report zero diagnostic drops; transition invalid counts are zero. Console's
64-line cap does not hide the recovered later events.

Times below are embedded epoch-normalized monotonic event/sample times in UTC,
not publication/download times or calibrated network latency. Parsed evidence,
assertions and integrity checks are in ignored `local/net2n-review-v1/`.

## Original EA exchanges and native transitions

Both endpoints complete all12 original startup invocations in order:
`1,1,15,16,23,24,31,13,3,4,5,6`. The first three Runtime8 exchanges have three
original callbacks at each end: CLIENT publishes/consumes three requests;
HOST publishes/consumes three ACKs. Their native returns are recorded.

| Event | CLIENT | HOST | Evidence |
| --- | --- | --- | --- |
| First pause | Runtime8 call `22:22:06.46964`; native pause1 at `.47616` | Runtime8 call `.47532`; native pause1 at `.47660` | Target305, original8 callback/consumption/return and post8 queue clears. |
| First Continue9 | Request published `22:22:10.40180`, consumed `.40198`, return `.40212` | Call `.39722`, ACK published `.40250`, consumed `.40260`, return `.40262` | Original `4a6c40` callback and native request/ACK publication and consumption. |
| First Continue1 | Request published/consumed `.40320`, return `.40342` | ACK published `.40370`, consumed `.40374`, return `.40376` | Original phase1 exchange; both scopes exit. |
| First resume | Pause cleared at `22:22:10.40352` | Pause cleared at `.40392` | PC `4c4c37`: pause0, other-pause0, cancellation0, world tick609 at both ends. |
| Second pause | Native pause1 at `22:22:13.79254` | Native pause1 at `.79320` | Original Runtime8 target413 exchange completes. |
| Second Continue9 | Request published `22:23:06.15154`, consumed `.15176`, return `.15192` | Call `.15010`, ACK consumed `.15234`, return `.15236` | Original callback/publication/consumption again recorded on both sides. |
| Second Continue1 | Request published/consumed `.15300`, return `.15328` | ACK consumed `.15404`, return `.15406` | Native phase1 exchange, returns and scope exits complete. |
| Second resume | Pause cleared at `22:23:06.15340` | Pause cleared at `.15412` | PC `4c4c37`: pause0, other-pause0, cancellation0, world tick825 at both ends. |
| Third pause | Native pause1 at `22:23:12.13234` | Native pause1 at `.13278` | Runtime8 target604 completes bilaterally; no third bilateral Continue follows. |

For each successful resume, `4c5a11`/`4c58b4` first observes pause1 after the
phase1 return; `4c4c37` then observes its original clear to0. Acceptance therefore
does not rest on an ACK or C++ destructor alone. Continue uses only CLIENT
`4c59f0`/`4c5a0c` and HOST `4c588d`/`4c58af`, original `(20,9)` then `(20,1)`.

Continue handoffs are CLIENT9=0, CLIENT1=12, HOST9=139, HOST1=31. CLIENT's
request9 callbacks precede its calls, so zero client9 yields are correct:
there is no pending request9 wait to admit. Handoff counts are contention-
dependent, not latency or frame-rate measurements. Global callback counts match:
phase9=2, phase8=3, phase1=4. The phase1 count includes two startup and two
Continue callbacks; it must not be read as four resume cycles.

## World/HUD time and presentation after Continue

Both machines reach these common boundaries:

| Boundary | World ticks | Displayed HUD ticks | Active updates / presentation requests |
| --- | --- | --- | --- |
| First pause / first resume | 609 | 97 | 96 /97 |
| Second pause / second resume | 825 | 313 | 312 /312 |
| Third pause | 1207 | 695 | 694 /693 |

World/HUD units are the original64-Hz ticks established by the existing native
consumer audit. Their boundary samples are not necessarily simultaneous: a
one-tick/request offset is not proof of a lost world update. Increments609→825
and825→1207, native pause clearing and later observer updates demonstrate race
reentry after both Continue operations.

After the second clear there are explicit active samples: CLIENT at
`22:23:10.15010`, tick1081,568 updates/566 requests; HOST at `22:23:09.49084`,
tick1039,526 updates/524 requests. These different sample times do not establish
state divergence. Both subsequently reach the same paused tick1207 boundary.

Fresh graphics aggregates also renew after each clear. After the first resume,
CLIENT's window ending `22:22:12.56612` records752 presentations and HOST's
mixed window ending `22:22:14.18000` records594. After the second, windows ending
`22:23:07.56666`/`22:23:09.18066` record1097/713, both latest reason0. These
windows include paused portions; presentation requests are not certified unique
visible frames, race-only FPS or equivalent performance windows.

| Active measurement scope | Valid real seconds | Simulation/lap seconds | Simulation/real | Observer tolerance | Discontinuities |
| --- | --- | --- | --- | --- | --- |
| CLIENT shared race | 10.84316016 | 10.84375 | 1.000054398 | 0.008729041097 | 0 |
| HOST shared race, tick1207 sample | 10.83728027 | 10.84375 | 1.000596988 | 0.007401299857 | 0 |
| HOST final accumulation, including later peerless running | 36.64978101 | 36.65625 | 1.000176508 | 0.007152290563 | 0 |

Ratios are within the recorded tolerances for these valid intervals only.
Long pauses are excluded: world time remains fixed while pause rendering and
the separate native wait clock can progress. Configured-race accumulations have
zero discontinuities; lifetime totals each retain one earlier discontinuity
already present in a countdown sample, plus one lifetime visibility break.
Do not call the entire page lifetime discontinuity-free or attribute that older
count to Continue.

Configuration observed here is640×480, Car/Rear View Detail Low, View Distance
Medium, Horizon/Effects Low and mirror enabled. This does not newly validate
High/Full, HD modes, all physics/animations or full-race network synchronization.

## Why the final logs differ

After the third paired pause, CLIENT Enter reaches native WndProc at
`22:23:23.76324`; its ring advances and a different12-byte native control send
is observed at `.77970` (ESI4 rather than the previous action1 resume sender).
HOST dispatches a12-byte tag8 control at `.78358`; its peer gate then becomes2.
The selected frontend resource and full control payload are not captured, so
no exact menu label or intention is asserted.

Both logs record **Close, opcode7**, at `.809`/`.810`. This is the virtual
stream Close (`stream.h`, `relay.cjs`), not EA barrier7, WebSocket close or
Reset opcode13. Established streams disappear; listener sockets3/5 remain and
transport `dead=0`. The record does not establish which local close happened first.

CLIENT shows cancellation1, enters the separate teardown barrier
`4a6a10(120,7)` at `22:23:23.88624` and reaches native return `4a6c38` at
`.88628`. `4c5560`/`4c556e` is the audited post-world teardown call. Native
`4a6a10` permits immediate return when cancelled. The observer changes3→0→1,
ending outside race. This old expected7 sample is not a pending wait at download.

HOST's peer gate later becomes1. Native peer activity/gate checks at `4a6a90`
and `4a6a96` skip ineligible peers via `4a6aa1`, without receiving an ACK.
This explains subsequent immediate returns without new callbacks. A read-only
comparison of211 instruction records in `4a6a10`, `4a6390` and `4c5560` against
the pinned Modern PE confirms these contracts.

| Final metric | CLIENT | HOST | Interpretation |
| --- | --- | --- | --- |
| Scoped calls / exits | 19 /19 | 43 /43 | CLIENT:12 startup +3 Runtime8 +2×(9,1). HOST:12 +11 Runtime8 +10×(9,1). |
| Runtime8 returns / callbacks | 3 /3 | 11 /3 | Three paired exchanges; eight later host returns have no peer exchange. |
| Continue9 returns / callbacks | 2 /2 | 10 /2 | Eight later host-local returns are not eight additional multiplayer successes. |
| Continue1 returns | 2 | 10 | Only two are paired cycles. |
| Latest observer reason | 1, outside race | 3, native pause | Different post-closure paths, not connected race snapshots. |
| World / displayed HUD ticks | 1207 /695 | 2859 /2347 | CLIENT leaves; HOST runs further locally and pauses again. |
| Last graphics window | 75 presents,0 triangles | 1278 presents,1,378,479 triangles | Both still request presentation; no unique-visible-frame claim. |
| Receiver wait stage | 2, transport wait | 2, transport wait | Not the previous stage3 inability to acquire VM. |

HOST's eight later local Continue returns have pause0/cancellation0 markers
and growing ticks. Its final Runtime8 return is `22:24:32.50584`, followed by
native pause1 at `.50590`. Main PC `4a6c38`, expected8, is a **return**, not
pending PC `4a6ab0`. A fresh receiver sample at `22:24:38.76520` has native
clock31717 versus30916 at that return and VM hold0.020ms. This is not the former
stopped-clock/long-hold signature. Exact final screen responsiveness/pixels are
not independently captured.

The former CLIENT later has native `hostRole=1`, EA state0. Reset routine
`4a6390` explicitly sets that bit to1 and state to0. The reset-like observation
does not turn its transport role into HOST, prove host migration or identify
execution of that unobserved reset PC. Its lobby snapshot also predates teardown
and must not override fresh transport/receiver evidence.

Downloads are1.263 seconds apart; the paths diverged about75 seconds earlier.
The difference is not merely a download offset. CLIENT's last distinct race
sample is `22:24:05.23168`, about32.9 seconds before download; graphics/transport
are newer. HOST's race sample is `22:24:34.53480`, about4.86 seconds before
download. Cached age measures first JS observation, not every channel's sample age.

No recorded abort, assertion, fatal WASM/JavaScript exception or transport-dead
state appears. The exact reason for the client leave and correctness of every
disconnect/exit path remain unvalidated. Nothing here demonstrates a new
Continue defect or justifies expanding admission.

## Acceptance and remaining limits

Validated: original two-machine startup; three paired pause entries; two paired
Continue9→1 exchanges; native pause clears; renewed world/HUD and presentation
at both ends; simulation ratios within tolerance for this sample; and the user's
functional confirmation in Safari.

Pending: full multiplayer races/results, prolonged connected sessions,
reconnection, leave/peer-loss correctness and other menu actions/configurations.
Eight host-only resumes cannot replace connected tests. No repeat of the
successful Continue test is requested.

Integrity checks confirm74 protected artifacts (previous69 plus five NET-2M),
318 NET-2M production-source fingerprints and eight unrelated files unchanged.
HEAD remains `bc0ec6e` on `port-web`, index empty. Only this report and
documentation status links change; ignored local files contain analysis evidence.
No new preview, cleanup, commit or push.
