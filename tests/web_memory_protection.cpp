// Real guest ABI / MemMap contract checks. No game data or driver activation.
#include <lib/winapp.h>
#include <winapi/kernel32.h>
#include <winapi/wrapper.h>
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>

class MemoryApp : public win32::WinApplication {
public: MemoryApp() : WinApplication("memory-contract", 0x400000,
    {{nullptr, 0x400000, 4096}, {nullptr, 0x402000, 4096}}) {}
};

int main()
{
    using namespace win32;
    using namespace win32::kernel32;
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    {
        MemoryApp app;
        x86::CPU cpu{};
        MemMap stack(4096), output(4096);
        // The software initializer's real sequence: VirtualAlloc(NULL, size,
        // MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE), then PAGE_READONLY. This is a
        // contract fixture, not execution/validation of the software renderer.
        auto region = VirtualAlloc(&app, cpu, nullptr, 8192, 0x3000, 4);
        NFS2_ASSERT(region);
        std::memset(&app.getMemory<void>(region), 0x5a, 8192);
        const auto out = output.getBlockStart() + 1; // Unaligned DWORD is valid x86.
        auto expectFailure = [&](DWORD address, DWORD size, DWORD protection,
                                 DWORD destination, DWORD error) {
            app.getMemory<DWORD>(out) = 0x12345678;
            SetLastError(&app, cpu, 1234);
            cpu.esp = stack.getBlockStart() + 128;
            app.getMemory<DWORD>(cpu.esp) = 0xfeedface;
            app.getMemory<DWORD>(cpu.esp + 4) = address;
            app.getMemory<DWORD>(cpu.esp + 8) = size;
            app.getMemory<DWORD>(cpu.esp + 12) = protection;
            app.getMemory<DWORD>(cpu.esp + 16) = destination;
            Wrapper<decltype(&VirtualProtect), &VirtualProtect>::stdcall(&app, cpu);
            NFS2_ASSERT(cpu.eax == 0 && cpu.esp == stack.getBlockStart() + 148);
            NFS2_ASSERT(GetLastError(&app, cpu) == error);
            NFS2_ASSERT(app.getMemory<DWORD>(out) == 0x12345678);
        };
        MEMORY_BASIC_INFORMATION before{}, after{};
        NFS2_ASSERT(VirtualQuery(&app, cpu, Packed<const void>(region), &before, sizeof(before)) == sizeof(before));
        for (DWORD protection : {1u, 2u, 4u, 8u, 0x10u, 0x20u, 0x40u, 0x80u, 0x104u})
            expectFailure(region, 8192, protection, out, 50);
        // Include every page touched by an unaligned interval; it still cannot
        // be enforced, rather than silently truncating to one page or succeeding.
        expectFailure(region + 4095, 2, 2, out, 50);
        expectFailure(region + 8191, 2, 2, out, 487);
        expectFailure(0x400000, 4096, 2, out, 50);
        expectFailure(0x401000, 1, 2, out, 487); // Image gap, not mapped.
        expectFailure(0, 1, 2, out, 487);
        expectFailure(region, 0, 2, out, 87);
        expectFailure(0xfffffff0, 32, 2, out, 87);
        expectFailure(0xffffffff, 1, 2, out, 487);
        for (DWORD invalid : {0u, 3u, 0x102u + 1u, 0x1000u, 0x202u + 0x100u, 0x604u})
            expectFailure(region, 1, invalid, out, 87);
        expectFailure(region, 1, 2, 0, 998);
        expectFailure(region, 1, 2, 0xfffffffe, 998);
        expectFailure(region, 1, 2, 0x401000, 998);
        expectFailure(region, 1, 2, output.getBlockStart() + 4094, 998);
        // Valid in-place output is not touched on failure, even if it aliases
        // the range that the caller wanted to protect.
        expectFailure(out, 4, 2, out, 50);
        NFS2_ASSERT(VirtualQuery(&app, cpu, Packed<const void>(region), &after, sizeof(after)) == sizeof(after));
        NFS2_ASSERT(std::memcmp(&before, &after, sizeof(before)) == 0);
        for (unsigned i=0; i<8192; ++i) NFS2_ASSERT(app.getMemory<BYTE>(region+i) == 0x5a);
        // No logical/native protection was installed. Ordinary writes continue
        // to work; this is evidence of the explicit limitation, not enforcement.
        app.getMemory<BYTE>(region) = 0x6b;
        NFS2_ASSERT(app.getMemory<BYTE>(region) == 0x6b);
        NFS2_ASSERT(VirtualFree(&app, cpu, Packed<void>(region), 0, 0x8000));
        expectFailure(region, 1, 2, out, 487);
        auto recycled = VirtualAlloc(&app, cpu, nullptr, 8192, 0x3000, 4);
        NFS2_ASSERT(recycled == region);
        expectFailure(recycled, 8192, 2, out, 50);
        NFS2_ASSERT(VirtualFree(&app, cpu, Packed<void>(recycled), 0, 0x8000));
        // Adjacent independent mappings must not be accepted as one allocation.
        MemMap first(4096), second(4096);
        NFS2_ASSERT(second.getBlockStart() == first.getBlockStart() + 4096);
        expectFailure(first.getBlockStart() + 4095, 2, 2, out, 487);
        std::puts("MEMORY-PROTECTION-CONTRACT-PASS: explicit failure, output/data unchanged, stdcall and mapping bounds");
        std::puts("Software initializer and protection faults were not executed; no native/guest permission enforcement is supplied.");
    }
    SDL_Quit();
    return 0;
}
