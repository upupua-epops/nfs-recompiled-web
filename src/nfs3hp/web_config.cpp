#include "web_config.h"
#include <cstring>
#ifdef __EMSCRIPTEN__
#include <emscripten/threading.h>
#endif

namespace nfs3hp {
bool isModernAudioDone(win32::WinApplication& app, x86::reg32 row)
{
    // Menu action row: kind at +0, NUL-terminated action list pointer at +0x10.
    // This is read-only; the original handler owns both changes and cancellation.
    if (!win32::MemMap::containsRange(row, 0x14) || app.getMemory<x86::reg32>(row) != 5) return false;
    const x86::reg32 name = app.getMemory<x86::reg32>(row + 0x10);
    static constexpr char done[] = "DONE_AUDIO_OPTIONS";
    // The real resource uses "escape DONE_AUDIO_OPTIONS". Like sub_4429c0,
    // match an entire space-delimited token, not the complete list or a prefix.
    // Its guest scratch buffer is 512 bytes. Validate each byte up to the NUL;
    // never read across an allocation or accept an unterminated action list.
    char actions[512];
    unsigned length = 0;
    for (; length < sizeof(actions); ++length) {
        if (name > UINT32_MAX - length || !win32::MemMap::containsRange(name + length, 1)) return false;
        actions[length] = app.getMemory<char>(name + length);
        if (!actions[length]) break;
    }
    if (length == sizeof(actions)) return false;
    for (unsigned begin = 0; begin < length;) {
        if (actions[begin] == ' ') {++begin; continue;}
        unsigned end = begin;
        while (end < length && actions[end] != ' ') ++end;
        if (end - begin == sizeof(done) - 1 && !std::memcmp(actions + begin, done, sizeof(done) - 1)) return true;
        begin = end;
    }
    return false;
}

void saveModernConfiguration(win32::WinApplication& app, x86::CPU& cpu,
    win32::MethodPtr writer, unsigned pc, const char* reason)
{
    // Execute on the same guest thread, under its existing VM lock. Borrow only
    // the current call stack, using the translator's CALL/RET convention. CPU,
    // flags, FPU and MMX belong to the interrupted menu and must remain intact.
    NFS2_ASSERT(writer && !cpu.terminate && cpu.esp >= 4);
    NFS2_ASSERT(win32::MemMap::containsRange(cpu.esp - 4, 4));
    NFS2_ASSERT(win32::MemMap::containsRange(0x6fbb40, 0x20f0));
    std::fprintf(stderr, "[config] confirmed %s at guest=0x%08x; invoking game writer=0x00472820 thread=%llu\n",
        reason, pc, static_cast<unsigned long long>(SDL_GetCurrentThreadID()));
#ifdef __EMSCRIPTEN__
    MAIN_THREAD_EM_ASM({Module['nfsUserStorage']?.configSaveRequested(UTF8ToString($0));}, reason);
#endif
    x86::CPU saved = cpu;
    saved.esp -= 4;
    writer(&app, saved);
    if (saved.terminate) cpu.terminate = true;
    else NFS2_ASSERT(saved.esp == cpu.esp);
#ifdef __EMSCRIPTEN__
    // A guarded writer can decline a save (state/allocation/I/O). Absence of a
    // valid close must remain visibly unsaved, even if an older file exists.
    MAIN_THREAD_EM_ASM({Module['nfsUserStorage']?.configSaveFinished();});
#endif
}
}
