#include <lib/webdiagnostics.h>
#include <lib/diagnostic_logging.h>

#ifdef __EMSCRIPTEN__
#include <cpu.h>
#include <cstdio>
#include <vector>
#include <emscripten/emscripten.h>
#include <emscripten/threading.h>
#include <emscripten/html5_webgl.h>
#include <SDL3/SDL_thread.h>
#include <SDL3/SDL.h>
#include <atomic>
#include <web_build_info.h>

extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_web_build_id()
{
    return NFS_WEB_BUILD_ID;
}

static std::atomic<unsigned> s_textTraceBudget{0};
static std::atomic<double> s_textTraceDeadline{0};

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_web_trace_text_input()
{
    if constexpr (!NFS_DIAGNOSTICS) return;
    s_textTraceDeadline.store(emscripten_get_now() + 10000);
    s_textTraceBudget.store(16);
    SDL_Window* focus = SDL_GetKeyboardFocus();
    SDL_Log("[text-input] ten-second name-edit probe armed; focus=%p active=%d textEvents=%d sdlMainThread=%d",
        focus, focus ? SDL_TextInputActive(focus) : false,
        SDL_EventEnabled(SDL_EVENT_TEXT_INPUT), SDL_IsMainThread());
}

namespace win32
{
void traceWebTextMessage(unsigned type, unsigned message, unsigned character)
{
    if constexpr (!NFS_DIAGNOSTICS) return;
    unsigned budget = s_textTraceBudget.load();
    if (!budget) return;
    if (emscripten_get_now() > s_textTraceDeadline.load())
    {
        s_textTraceBudget.store(0);
        return;
    }
    if (!s_textTraceBudget.compare_exchange_strong(budget, budget - 1)) return;
    SDL_Window* focus = SDL_GetKeyboardFocus();
    SDL_Log("[text-input] SDL=0x%x -> Win32=0x%x value=0x%x focus=%p active=%d thread=%llu",
        type, message, character, focus, focus ? SDL_TextInputActive(focus) : false,
        static_cast<unsigned long long>(SDL_GetCurrentThreadID()));
}

void traceWebGraphics(const char* operation, const void* window, const void* context,
                      bool success, const char* error)
{
    if (!NFS_DIAGNOSTICS && success) return;
    static thread_local unsigned successes = 0;
    if (success && successes++ >= 24) return;
    std::fprintf(stderr,
        "[graphics] %s success=%d window=%p context=%p active=%p thread=%llu runtimeThread=%d error=\"%s\"\n",
        operation, success, window, context,
        reinterpret_cast<void*>(emscripten_webgl_get_current_context()),
        static_cast<unsigned long long>(SDL_GetCurrentThreadID()),
        emscripten_is_main_runtime_thread(), error ? error : "");
    if (!success)
    {
        const int length = emscripten_get_callstack(EM_LOG_JS_STACK, nullptr, 0);
        if (length > 0)
        {
            std::vector<char> stack(length + 1);
            emscripten_get_callstack(EM_LOG_JS_STACK, stack.data(), int(stack.size()));
            std::fprintf(stderr, "[graphics] C++/WASM call stack:\n%s\n", stack.data());
        }
    }
}

void traceWebCanvas(const char* stage)
{
    if constexpr (!NFS_DIAGNOSTICS) return;
    EM_ASM({
        const canvas = Module['canvas'];
        err('[canvas caller] ' + UTF8ToString($0) + '; worker=' + ENVIRONMENT_IS_PTHREAD +
            '; canvasType=' + (canvas ? canvas.constructor.name : 'none'));
    }, stage);
    MAIN_THREAD_EM_ASM({
        const canvas = typeof document === 'object' ? document.querySelector('#canvas') : null;
        err('[canvas main] ' + UTF8ToString($0) + '; worker=' + ENVIRONMENT_IS_PTHREAD +
            '; exists=' + !!canvas + '; size=' + (canvas ? canvas.width + 'x' + canvas.height : 'none') +
            '; transferred=' + !!(canvas && canvas.controlTransferredOffscreen));
    }, stage);
}

void reportWebMessageBox(const char* caption, const char* text, unsigned int type,
                         const x86::CPU& cpu)
{
    const char* title = caption ? caption : "";
    const char* message = text ? text : "";
    // stderr uses Emscripten's worker-aware printErr path, which the launcher
    // records. Do this before the UI proxy so the original error survives even
    // if the main thread can no longer service UI requests.
    std::fprintf(stderr,
        "[messagebox] type=0x%08x ip=0x%08x esp=0x%08x worker=%d\n"
        "[messagebox] caption:\n%s\n[messagebox] message:\n%s\n",
        type, unsigned(cpu.ip), unsigned(cpu.esp),
        !emscripten_is_main_runtime_thread(), title, message);
    const int length = emscripten_get_callstack(EM_LOG_JS_STACK, nullptr, 0);
    if (length > 0)
    {
        std::vector<char> stack(length + 1);
        emscripten_get_callstack(EM_LOG_JS_STACK, stack.data(), int(stack.size()));
        std::fprintf(stderr, "[messagebox] C++/WASM call stack:\n%s\n", stack.data());
    }
    std::fflush(stderr);
    // Synchronous dispatch copies both strings while their C++ storage is
    // still alive. No DOM operation or browser alert executes in a pthread.
    MAIN_THREAD_EM_ASM({
        if (typeof Module['onGameMessage'] === 'function') {
            Module['onGameMessage']({
                caption: UTF8ToString($0), message: UTF8ToString($1), type: $2,
                mainRuntimeThread: !ENVIRONMENT_IS_PTHREAD
            });
        }
    }, title, message, type);
}
}
#endif
