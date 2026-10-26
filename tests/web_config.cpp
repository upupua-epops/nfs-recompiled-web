// Menu save adapter contract, using synthetic memory, never game assets.
#include <web_config.h>
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>

class ConfigApp : public win32::WinApplication {
public: ConfigApp() : WinApplication("config-adapter", 0x400000, {{nullptr, 0x400000, 0x300000}}) {}
};
static unsigned calls;
static void writer(win32::WinApplication* app, x86::CPU& cpu)
{
    ++calls;
    app->getMemory<x86::reg32>(cpu.esp - 4) = 0xabcdef01;
    cpu.eax = 0xdeadbeef; cpu.ecx = 123; cpu.flags.eflags = 0;
    cpu.fpu.push(3.5); cpu.esp += 4; // The translated no-argument RET convention.
}

int main(int argc, char** argv)
{
    using namespace win32;
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    {
        ConfigApp app; MemMap stack(4096); x86::CPU cpu{};
        cpu.init(0, 0); cpu.esp = stack.getBlockStart() + 2048;
        if (argc > 1 && !std::strcmp(argv[1], "missing-target")) {
            app.dynamic_call(0xdeadbeef, cpu); return 99;
        }
        if (argc > 1 && !std::strcmp(argv[1], "invalid-stack")) cpu.esp = 0;
        app.getMemory<x86::reg32>(0x400000) = 5;
        app.getMemory<x86::reg32>(0x400010) = 0x400100;
        std::strcpy(&app.getMemory<char>(0x400100), "DONE_AUDIO_OPTIONS");
        NFS2_ASSERT(nfs3hp::isModernAudioDone(app, 0x400000));
        std::strcpy(&app.getMemory<char>(0x400100), "escape DONE_AUDIO_OPTIONS");
        NFS2_ASSERT(nfs3hp::isModernAudioDone(app, 0x400000));
        std::strcpy(&app.getMemory<char>(0x400100), "CANCEL_AUDIO_OPTIONS");
        NFS2_ASSERT(!nfs3hp::isModernAudioDone(app, 0x400000));
        std::strcpy(&app.getMemory<char>(0x400100), "DONE_AUDIO_OPTIONS_suffix");
        NFS2_ASSERT(!nfs3hp::isModernAudioDone(app, 0x400000));
        std::memset(&app.getMemory<char>(0x400100), 'X', 512);
        NFS2_ASSERT(!nfs3hp::isModernAudioDone(app, 0x400000));
        NFS2_ASSERT(!nfs3hp::isModernAudioDone(app, 0xfffffffc));
        app.getMemory<x86::reg32>(0x400010) = 0xfffffff8;
        NFS2_ASSERT(!nfs3hp::isModernAudioDone(app, 0x400000));
        app.getMemory<x86::reg32>(0x400010) = 0x6ffffe;
        app.getMemory<x86::reg16>(0x6ffffe) = 0x4f44; // No terminator before image end.
        NFS2_ASSERT(!nfs3hp::isModernAudioDone(app, 0x400000));
        app.getMemory<x86::reg32>(0x400010) = 0x400100;
        std::strcpy(&app.getMemory<char>(0x400100), "DONE_AUDIO_OPTIONS");
        app.getMemory<x86::reg32>(0x400000) = 4;
        NFS2_ASSERT(!nfs3hp::isModernAudioDone(app, 0x400000));
        const x86::CPU before = cpu;
        nfs3hp::saveModernConfiguration(app, cpu, writer, 0x44aff8, "synthetic-test");
        NFS2_ASSERT(calls == 1 && !std::memcmp(&before, &cpu, sizeof(cpu)));
        std::puts("CONFIG-ADAPTER-PASS: checked menu identity, cancel/invalid rejection, writer ABI and complete CPU preservation");
    }
    SDL_Quit(); return 0;
}
