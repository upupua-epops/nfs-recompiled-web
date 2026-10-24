#include <SDL3/SDL.h>
#include <winapi/user32.h>
#include <winapi/kernel32.h>
#include <cpu.h>
#include <cstdio>
#include <string>
#include <emscripten/threading.h>

int main()
{
    NFS2_ASSERT(!emscripten_is_main_runtime_thread());
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    x86::CPU cpu{};
    const std::string text = "Worker diagnostic\nUTF-8: español <text>\n" +
        std::string(8192, 'x') + "\nEND-OF-FULL-MESSAGE";
    NFS2_ASSERT(win32::user32::MessageBoxA(nullptr, cpu, 0, text.c_str(),
                 "Worker diagnostic regression", 0x10) == 0);
    NFS2_ASSERT(!cpu.terminate);
    win32::kernel32::ExitProcess(nullptr, cpu, 42);
    NFS2_ASSERT(cpu.terminate);
    std::puts("DIAGNOSTIC-TEST-PASS: MessageBox returned; fatal caller terminated; exit=42");
    SDL_Quit();
    return 42;
}
