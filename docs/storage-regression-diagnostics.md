# Storage and Audio menu regressions

This investigation preserves checkpoint
`2f6ae2da8f9922db5eeb97a22aa418bd7f84176a` and the previous persistence work.
The persistence checkpoint is titled **Persist player settings and fix audio
menu callback translation**. Modern is the only active variant,
at **http://127.0.0.1:8001/nfs3hp.html**. The runtime database remains
**`/nfs3-user`**; it was not deleted, renamed or reset.

## Affected artifacts and evidence

The user's supplied log for **nfs3-modern-storage-20261025T235943Z** is 51,792
bytes, SHA-256
`10246f22f028bb774658c6b9721e4e078393ddb39612095e646a78a456724089`.
It reports matching page/server/WASM IDs, two restored files, missing
`/game/fedata/config/config.dat`, and a fatal worker exception at
`2026-10-26T00:21:55.171Z`. It supplies no instruction byte offset.

The affected directory `build/web-modern-storage` was not rebuilt or edited.
Its HTML, JS, WASM and data SHA-256 values match its original `build-info.json`.
Its exact symbol map resolves index 1131 to `sub_445e60`, 1255 to `sub_44b230`,
350 to SDL_main, and 349 to main. These are the available symbols for the
user's actual stack, not symbols from a later build.

The same Audio crash was reproduced with native Safari keyboard navigation on
those exact artifacts. The separate existing Debug build
`nfs3-modern-debug-20261026T000003Z` exposed the deeper path:
`sub_44b230 → sub_44ab40 → sub_44a960 → sub_46cc50 → sub_46ab10 → sub_469480
→ WinApplication::dynamic_call → Method::operator()`.
Debug reported a mismatched indirect-call signature instead of the optimized
build's out-of-bounds trap. Neither wrapper error alone diagnoses the defect.

Ignored evidence, screenshots, build metadata and source hashes are under
`local/storage-regression-audit/`. Browser tests use Safari's isolated WebDriver
profile, not the user's normal profile. No complete race is automated.

## Demonstrated Audio defect

The pinned PE is still SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
At guest `0x437732`, it stores **`0x437740`** in the Menu Sounds slider's `+0x78`
callback field. At `0x43772b`, it stores **`0x437758`** at `+0x2c` for interaction.
The earlier translation registered the routine starting at `0x43773e`, two
padding NOP bytes before the actual first entry. Neither callback address was
registered. The omission predates persistence at the preserved checkpoint.

At guest **`0x46950d`**, `FF 56 78` invokes `[esi+0x78]`. A checked Debug replay
reported the missing target `0x00437740`, widget EAX=ESI=`0x00613a9c`,
EBX=`0x00437740`, ESP=`0x00bc0c88`, EBP=`0x00bc0ca4`, thread 6551008.
The first invalid C++ operation was dereferencing the end iterator returned by
`m_methods.find(address-0x400000)` in `WinApplication::dynamic_call`. Subsequent
reads/calls through that nonexistent Method had undefined behavior. This is
not evidence of a freed DirectSound buffer or a bad IndexedDB payload.

`scripts/modern-layout.json` now identifies both exact callback entries, checked
against their PE consumers. Regeneration emits registered aliases with an entry
label after the padding. No generated C++/JS/WASM was hand edited. Unknown guest
instructions remain fatal. The checked lookup in `include/lib/winapp.h` and
`src/lib/winapp.cpp` retains explicit termination, printing the target, CPU
registers and thread instead of dereferencing a missing method.

The precise failing WASM byte offset of the user's old optimized run remains
unavailable because its log does not contain one. The exact symbols, native
reproduction, checked replay and PE instruction/consumer checks are separate
pieces of evidence; Debug register values are not claimed to be captured from
the user's original optimized run.

## Demonstrated configuration defect and supported web contract

The initial Single Race name callback is **`sub_44af90`**, not the separate
Player 1 Name/Personal Data callback `sub_45cdd0`. The former copies the accepted
name into `0x6fd2fc`, within the config block `0x6fbb40..+0x20f0`. Its successful
branch sets result 5 at `0x44aff8`; cancel and chat branches differ. Neither name
callback calls the config writer. Native editing to JMG and confirmation were
observed leaving no config file in the old implementation. Capturing closed
files cannot persist changes that the game has not written.

The original writer **`sub_472820`** is reused, including its allocation, guards,
native 8432-byte format/header, file helper and close. Existing callers include
normal game quit, save/load helpers and race entry; Exit Game is not required
by the web contract. This task does not invent a name/profile format.

`disassemble_nfs3hp_modern.py` supplies explicit web-only save points to
`disasm/application.py`:

- `0x44aff8`: initial Single Race name accepted and copied.
- `0x45ce27`: Player 1 Name editor accepted and copied. Its PE setup at
  `0x45cf2d` pushes callback `0x45cdd0`; that actual entry is now explicitly
  registered, preserving the sixteen preceding zero bytes.
- `0x438208`: Audio handler's non-cancel branch, only when the checked action
  row contains the complete `DONE_AUDIO_OPTIONS` token.

The Audio resource uses **`escape DONE_AUDIO_OPTIONS`**. The original matcher
`sub_4429c0` tokenizes with a space delimiter at `0x5389e8`. The adapter checks a
bounded, mapped, NUL-terminated list and whole space-delimited tokens. Comparing
the entire list was an intermediate implementation error found during real UI
testing; that intermediate build's Audio change is not counted as persisted.
`CANCEL_AUDIO_OPTIONS` restores the original settings in its own branch and does
not request this save. Other menus are not silently advertised to save on every
click; their existing writers and the file whitelist remain in effect.

`src/nfs3hp/web_config.cpp` validates new guest-memory accesses and invokes the
original writer on the same guest thread under its existing VM lock, with a
CPU copy and the translator's CALL/RET stack convention. It preserves registers,
flags, FPU/MMX and the caller's stack pointer; termination still propagates.
There is no per-frame write, separate memory model or new binary serializer.

The main-thread file-close bridge keeps the native path pointer alive through
its synchronous proxy, copies bytes before the worker can reopen the file, and
performs IndexedDB work later on immutable snapshots. The asynchronous digest
does not retain a pointer into guest memory. Closing a resource can hold the
existing resource lock, but the main-thread capture does not call back into the
guest or wait for IndexedDB. No pointer-lifetime or transaction-overlap defect
was demonstrated in that bridge during this investigation.

`web/user-storage.js` exposes the confirmed-menu request as pending until a
valid config close is captured and IndexedDB confirms it. If the guarded game
writer returns without that close, the UI reports an unsaved error, preserving
the old database. A successful older transaction or durability-button result
cannot label newer pending settings saved. Reload before confirmation can lose
the new change; beforeunload is not used as a guarantee.

These are independent identified defects: a missing translated callback and an
absent game-file write on OK. Persisted=false means no durability grant, not
that ordinary IndexedDB transactions failed.

## Restored file metadata

The old user log does not name its two restored files, so it cannot establish
their individual identities or hashes. The equivalent isolated Safari replay
identified `fedata/stats/carspecs/player1.spc` and `player2.spc`, each 2400 bytes,
each SHA-256
`0a3545322f9db312ebbd53a35ce30d42c2d2e977216cecafeb48cd1e0528bf90`.
Config.dat was absent. These SPCs contain car specifications, not player names.
New restore and confirmed-commit logs include each path, size and SHA-256,
without dumping file contents. They will identify the user's actual files in
the next normal-profile run. Existing schema/integrity validation is retained.

## Verification boundary

`tests/test_modern_menus.py` compiles and executes a synthetic padded-entry
fixture, and checks real callback stores/commit addresses against the pinned PE
when that local binary is available. Existing indirect-jump, instruction and
routine-merge tests remain in the suite. This does not implement any CRT opcode.

`tests/web_config.cpp` checks actual adapter behavior: complete action tokens,
the resource's escape prefix, cancel/prefix rejection, invalid/unterminated
strings and boundaries, writer CALL/RET behavior and full CPU preservation.
Separate failing invocations verify missing-target diagnostics and invalid-stack
termination. `scripts/check-safari-storage.py` retains isolated namespaces and
explicit transaction barriers, adding pending-menu and declined-writer cases.
Synthetic tests do not substitute for the real UI flows.

The standalone Player 1 Name editor has a PE-verified callback/save point; its
opening and confirmation still require a successful native UI test before being
claimed validated. Initial Single Race name editing is a separate flow.

See [local-storage.md](local-storage.md) for the final active build IDs and
completed technical/browser checks. The 60 unsupported CRT sites and the
documented PlaySoundA subset remain limitations. Audible quality, complete races,
other settings/save modes and normal-profile retention across restarting Safari
require user validation. No other browser is opened or tested.

## Subsequent user validation and deferred report

The user manually confirms that **nfs3-modern-storage-fixed-20261026T225248Z**
in Safari retains the name after OK, saving and reload, and that Options → Audio
works and retains changed settings after reload. These user UI results are
separate from the technical/automated checks above. They do not establish a
completed race, audible quality or every editor/settings path for this build.

The user also reports a freeze at **Options → Credits → More**, explicitly
classified low priority and deferred. This report is recorded without reproducing
or investigating that route. Its cause and any relation to other limitations
remain undetermined; it is outside the subsequent CRT task as well.
