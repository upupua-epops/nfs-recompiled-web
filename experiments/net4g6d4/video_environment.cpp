#include "webgl_device.h"
#include <cstring>

// Exercise the actual context discovery separately from the EA fixture.
// No globals are installed in Node and no guest API is substituted.
int main(int argc, char** argv) {
    if (argc == 2 && std::strcmp(argv[1], "sdl") == 0) {
        const bool ready = SDL_Init(SDL_INIT_EVENTS | SDL_INIT_VIDEO);
        const auto desktop = ready ? SDL_GetPrimaryDisplay() : 0;
        std::fprintf(stderr, "NET4G6D4-SDL init=%d display=%u error=%s\n",
                     ready, unsigned(desktop), SDL_GetError());
        SDL_Quit();
        return ready && desktop ? 0 : 78;
    }
    const int hasDocument = EM_ASM_INT({ return typeof document !== "undefined"; });
    driver_glide3::WebGLDevice device;
    const bool verified = device.probe();
    std::fprintf(stderr, "NET4G6D4-DISCOVERY document=%d runtimeMain=%d browserMain=%d verified=%d\n",
                 hasDocument, emscripten_is_main_runtime_thread(),
                 emscripten_is_main_browser_thread(), verified);
    return verified ? 0 : 78;
}
