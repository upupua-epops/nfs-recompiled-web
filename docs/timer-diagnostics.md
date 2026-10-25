# Timer startup — Safari 26.2

Historical base-port record. Modern is now the sole active target; use
[the active Modern guide](modern-active-development.md) for current build,
preparation, serving and validation instructions.

Current checkpoint: the user later completed one full race manually in Safari 26.2
with `nfs3-perf-20261024T205132Z`. The historical measurements and pending-test
statements below describe the earlier automated investigations, not a completed
automatic race. See [manual-validation.md](manual-validation.md) for validation
scope and the unexplained transient RACE return.

Historical startup phase. The user subsequently reached menus and races but
reported severe performance problems. See [performance-diagnostics.md](performance-diagnostics.md)
for the current profile and measurements.

Build: **nfs3-20261024T185421Z**. Game URL:
**http://127.0.0.1:8001/nfs3hp.html**.

## Confirmed timer failure

The original startup calls `sub_4f8930 → sub_48eff0` to initialize the timer,
then `sub_4f1ef0` to calibrate CPU performance. Initialization schedules the
original callback `sub_48ed30` and waits for its heartbeat using `SleepEx`.
After two unsuccessful waits it clears the rate at `0x5643d8`; CPU calibration
then aborts with `INITTIMER MUST BE INITIALIZED TO MEASURE CPU PERFORMANCE`.

SDL3 3.4.2's Emscripten implementation in `src/timer/SDL_timer.c` uses
`emscripten_set_timeout` on the calling worker. The translated game occupies that
worker's JS event loop throughout execution. `SleepEx` releases the VM execution
mutex, but does not return to that JS event loop. In baseline Safari build
`nfs3-20261024T184134Z`, `SDL_AddTimer` returned nonzero IDs twice, with no SDL
error, yet neither callback ran before the original fatal check.

## Source changes

For Emscripten, `Timer` now uses one SDL pthread with a deadline queue and a
condition variable. It invokes the original callbacks through
`WinApplication::runThread`, retaining the VM execution lock and existing
one-shot semantics. No CPU frequency, heartbeat or original check is bypassed.
Cancellation uses shared state so deleting a timer cannot invalidate the queued
callback's storage. Application destruction stops and joins the scheduler before
freeing game resources. Timer creation failure returns zero from `timeSetEvent`.
Desktop builds retain the SDL timer backend.

The timer test runs a blocking C++ caller that never returns to JS: four chained
callbacks must execute on a different pthread, a canceled callback must not run,
and destroying/recreating the application must cancel pending work and restart
the scheduler without waiting for a five-second deadline. It passed in Node/WASM.
This test does not validate game simulation timing or audio.

## Next startup failure found and corrected

Real Safari build `nfs3-20261024T184811Z` executed the timer callbacks, passed the
CPU check and scanned car data. It then aborted with:

```
openhandlea - OPEN FAILED ON `.\fedata\save\text.eng`
```

The staging configuration omitted a second text root. Original
`SETUP/ENGLISH/SETUP.INS` contains both entries at byte offsets 41098 and 41129;
the translated parser `sub_4a6e10` stores each nonempty line in a 128-byte slot
starting at `0x7a2634`. Slot 17 must contain the text root. The omission shifted
save, statistics, configuration, movies and later entries. This was an error in
our reconstructed configuration, not a missing original `TEXT.ENG`.

`prepare-web-data.py` now writes 27 entries, retaining both text roots. It created
**local/web-data-paths** without overwriting either previous staging directory or
the CD extraction. All 965 original asset hashes remain unchanged. The runtime
check now verifies consumer slots and readability of original text, records,
platform configuration and intro movie files, in addition to every asset hash.
The build script uses the corrected staging directory by default.

## Verification

- Real Safari 26.2 ran build `nfs3-20261024T185421Z` for 120 observation
  iterations (approximately 130 seconds after Start), with matching page,
  server, WASM and worker IDs. Original timer callbacks and context commits
  executed; no assertion, MessageBox, process exit, `alert` exception or proxy
  error was recorded. The previous CPU and text-open aborts did not recur.
- This run used the explicit DOM diagnostic click because Safari's native
  WebDriver click returned without invoking the Start handler. Screenshots were
  completely black across the whole page, including HTML outside the canvas.
  They cannot establish that the menu was displayed. **Menu, controls, audio and
  a completed race remain unvalidated.** The page status remained “Starting the
  game…”, so it is not used as evidence of reaching a menu.
- Debug build and link with DWARF, function symbols, assertions and GL checks.
- Runtime/build identity, all 965 original hashes, path slots and MEMFS writes pass.
- Worker message, main-thread notification and fatal termination regression passes.
- Positive/negative original CD guard tests pass with unchanged mprotect returns.
- Timer callback, cancellation, shutdown and restart test passes.
- Launcher rejects stale server/WASM identities in the simulated DOM test.

The original fatal checks and worker-compatible diagnostic reporting remain.
`mprotect` warnings still return zero; the timer fix does not change them.
No Modern Patch, multiplayer, original executable execution, commit or push.

Evidence is kept under `local/web-build-logs/`: `timer-build.log`,
`web-timers-check.log`, `timer-safari-dom-start.log` / `.json`,
`timer-paths-build.log`, and `timer-paths-*-check.log`.
The final browser evidence is `nfs3-20261024T185421Z-safari-script.log`, `.json`,
`.png` and `safari-timer-paths-120s-check.log`. The earlier 60-iteration observation
is preserved as `nfs3-20261024T185421Z-safari-script-60s.*`; the native-click run
without game execution is `nfs3-20261024T185421Z-safari.*`.

Next validation requires opening the game URL in an ordinary Safari window,
checking the visible build ID, pressing **Start game**, waiting at least two
minutes for this diagnostic build, and reporting the actual screen. Use **Enable
audio**, test menu navigation if available, and **Download log** before reloading.
If the canvas stays black, report whether the page controls and log remain
visible. Do not count a menu or race as passed until that interaction is observed.

## Repeating the browser test

```
bash scripts/build-web.sh
python3 scripts/serve-web.py
# With the existing safaridriver running on local port 4444:
python3 scripts/check-safari-startup.py
```

The game server uses only port 8001; 4444 is WebDriver's control connection.
The helper checks whether Start actually executed, observes up to 60 seconds,
records fatal messages and exits (including code zero), and saves log/JSON/PNG.
If native WebDriver clicks do not activate Start, the explicit diagnostic option
`--start-via-script` runs that same handler in real Safari; it does not validate
trusted keyboard/mouse input or audio activation. A ready runtime alone fails the
startup check. Inspect actual visuals and interaction separately: neither a
successful context call nor an observation without an exception validates the
menu or a completed race.
