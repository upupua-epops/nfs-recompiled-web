# Historical renderer startup — Safari 26.2

Historical base-port record. Modern is now the sole active target; use
[the active Modern guide](modern-active-development.md) for current build,
preparation, serving and validation instructions.

This phase was verified with **nfs3-20261024T182723Z**, before timer/path fixes and
the [later manually completed race](manual-validation.md). Game URL:
**http://127.0.0.1:8001/nfs3hp.html**.

## Confirmed causes

`Renderer::m_renderer` is the SDL_GLContext returned by SDL_GL_CreateContext,
not an SDL_Renderer. Symbols resolved the failing path to:

`voodoo2a::sub_a84020 → IDirectDraw2::SetCooperativeLevel → Renderer::Renderer → SDL_GL_CreateContext`.

The game runs in a pthread while the canvas belongs to the main thread. The
initial link lacked OFFSCREEN_FRAMEBUFFER and did not transfer an OffscreenCanvas.
Its generated JS returned zero when the worker could not find the canvas; SDL
therefore returned a null context and the preserved assertion fired.

Enabling the main-thread proxy created the first context in actual Safari build
`nfs3-20261024T181528Z`. Glide's grSstWinOpen then exposed a second real failure:

> Cannot create multiple webgl contexts per window

DirectDraw and Glide construct separate Renderer objects for the same window;
SDL's web backend supports only one context per window. The proxy flag alone
was insufficient.

## Source corrections

- OFFSCREEN_FRAMEBUFFER enables WebGL proxying without transferring the canvas.
  Presentation explicitly calls emscripten_webgl_commit_frame because SDL's web
  SwapWindow does not commit this framebuffer without Asyncify.
- Renderer objects share one context using a strong shared_ptr per renderer and
  a weak reference in Window. The final owner destroys it; each renderer keeps
  its own texture/presentation resources. The SDL window handle is retained so
  cleanup does not depend on an already destroyed Win32 Window object.
- Context creation and MakeCurrent results remain asserted. SDL_GetError is
  captured immediately on failure. Diagnostics include pointers, active context,
  caller/main-runtime thread identity and stacks; successful traces are bounded.
- Shared-context build `nfs3-20261024T182335Z` revealed that Glide cleanup deleted
  a framebuffer without an active context. The destructor now makes the context
  current for cleanup and then releases it, rather than ignoring the GL failure.
- Browser errors retain their name, message and stack. Game messages remain
  compatible with workers and preserve original fatal termination.

## Browser evidence at this phase

After the user enabled remote automation, Safari 26.2 accepted WebDriver. The
182723Z test navigated to 8001 and started game main. Page/server/WASM/worker IDs
matched; the worker had no canvas and the main thread did. Context creation,
reuse by Glide, activation/release and commit succeeded. The m_renderer and
cleanup failures no longer occurred. The next original-game abort was:

> getcpuspeed - INITTIMER MUST BE INITIALIZED TO MEASURE CPU PERFORMANCE

Its stack reaches Application::sub_4f1ef0 from sub_4f8930, checking rate 0x5643d8.
No fabricated rate or skipped fatal check was used. The timer was investigated
next, as recorded in [timer-diagnostics.md](timer-diagnostics.md). A successful
context/commit alone did not validate a menu, image or completed race.

mprotect continued returning zero during passing context creation/reuse. Its
results were not changed, and earlier post-exception proxy errors were not
assumed to be the primary cause.

Local historical evidence: `local/web-build-logs/nfs3-20261024T182723Z-safari.*`,
`renderer-proxy-only/`, `nfs3-20261024T182335Z-safari.*` and `renderer-*-check.log`.
These files stay outside Git. Current default profiles/server behavior are in
[web-port.md](web-port.md); explicitly use `--directory build/web-debug` when
serving Debug. Restart only the verified project server, never unrelated port
occupants. Do not manually modify generated JS/WASM.
