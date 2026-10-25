# Historical Safari startup diagnostics — 2026-10-24

Historical base-port record. Modern is now the sole active target; use
[the active Modern guide](modern-active-development.md) for current build,
preparation, serving and validation instructions.

This records the initial failure, before the later manually completed race.
See [manual-validation.md](manual-validation.md) for the current evidence scope.

## Original worker alert failure

SDL initialized in Safari 26.2 with cross-origin isolation, then a pthread raised
`ReferenceError: Can't find variable: alert`. At that stage no menu/race was
validated. The translated `nfs3hp::Application::sub_4b6320`
(`src/nfs3hp/disassembly/nfs3hp.25.cpp`) checks installation mode via `sub_4b62a0`.
The prepared configuration uses `local`, so it searches for CD marker `D:NFS3.EXE`
through `sub_4f0330`. The file bridge maps this to `/game/nfs3.exe`.

The first staging copy contained only FEDATA/GAMEDATA and lacked that marker.
The original code called MessageBoxA, caption `Need For Speed 3`, type `0x30`:

> To play Need For Speed III you must have the game CD in the CD-ROM drive

SDL3 3.4.2's Emscripten MessageBox implementation without Asyncify used
`EM_ASM({ alert(...) })` on the caller's worker, where alert does not exist. This
secondary exception hid the real missing-CD message. The original translated CD
guard was reproduced in a real WASM pthread under Node, including both positive
and negative cases. No Windows executable or full graphics startup ran in that
isolated test. The alternative hypothesis about the simulated `C:\nfs2se\`
directory was rejected by the passing positive guard; that directory was not
changed on speculation.

## Changes and preserved failure semantics

`reportWebMessageBox` writes the entire title, text, type, CPU state and stack
before synchronously copying strings to a `MAIN_THREAD_EM_ASM` UI callback. The
page uses textContent, not HTML insertion or a worker alert. The wrapper's return
convention is unchanged. Fatal callers still proceed to ExitProcess and retain
`cpu.terminate`; an original exit code zero does not prove startup success.

Data preparation includes the untouched CD NFS3.EXE only as a non-executable data
marker. It neither replaces the repository's translation input nor regenerates
code. The corrected staging copy has 965 originals (478,334,241 bytes); preceding
staging copies and the original archive/extraction remain intact. A later path
fix produced `local/web-data-paths` with 27 configuration entries; see
[timer-diagnostics.md](timer-diagnostics.md).

## mprotect and secondary proxy errors

MemMap still calls mprotect and checks its real return. This SDK's
`system/lib/libc/emscripten_syscall_stubs.c::__syscall_mprotect` reports an unsupported
syscall and returns zero without OS-style page protection. Debug logs addresses,
sizes, permissions and results for initial calls and all failures. errno is only
an error indicator after a failing return. Nothing converts a failure to success.

Both positive and negative CD probes have the warnings with successful returns;
they do not cause the CD message or alert exception. Later performance work
explicitly counts repetitions of this exact known warning while preserving the
first message and all unrelated errors. Proxy errors after the original worker
exception were treated as possible consequences, not a demonstrated independent
cause; the corrected diagnostic probes did not reproduce them.

## Verification and reproduction

```sh
source "/Volumes/WD Black SN770 2TB/Development/emsdk/emsdk_env.sh"
NFS_WEB_MODE=debug bash scripts/build-web.sh
node scripts/check-web-diagnostics.cjs build/web-debug
node scripts/check-web-build.cjs build/web-debug
```

The worker regression checks >8 KiB UTF-8 text, named C++/WASM stack, main-thread
notification and fatal exit 42. The negative CD probe removes only the MEMFS
marker and verifies the original message/termination; the positive probe verifies
the original marker passes without a message. Originals on disk are untouched.

Debug retains DWARF/function names, `.symbols`, assertions and GL/stack checks.
Resolve offsets against the exact matching WASM, for example:

```sh
python3 "$EMSDK/upstream/emscripten/tools/emsymbolizer.py" -t file build/web-debug/nfs3hp.wasm 0xOFFSET
```

Use the Python script: this SDK's launcher failed with the volume path containing
spaces. Local logs are under ignored `local/web-build-logs/`; do not commit those
logs or generated artifacts. Reference: [Emscripten debugging](https://emscripten.org/docs/porting/Debugging.html)
and [MAIN_THREAD_EM_ASM](https://emscripten.org/docs/api_reference/emscripten.h.html#c.MAIN_THREAD_EM_ASM).

The existing Safari driver initially rejected automation because remote automation
was disabled. The user later enabled it; actual browser checks then progressed
through the subsequent renderer/timer failures. Those checks were not the later
manual completion proof. The game URL remains **http://127.0.0.1:8001/nfs3hp.html**.
