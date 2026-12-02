#include <winapi/gdi32.h>
#include <x86.h>
#include <lib/diagnostic_logging.h>
#include <lib/displaycontext.h>
#include <winapi/kernel32.h>

namespace win32 { namespace gdi32
{

int GetDeviceCaps(WinApplication* app, x86::CPU& cpu, HDC hdc, int index)
{
    auto* context = dynamic_cast<DisplayContext*>(app->getResource(hdc));
    if (!context)
    {
        kernel32::SetLastError(app, cpu, 6);
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[display] GetDeviceCaps invalid DC=0x%x", hdc);
        return 0;
    }
    const SDL_DisplayMode* mode = SDL_GetDesktopDisplayMode(context->display);
    if (!mode)
    {
        kernel32::SetLastError(app, cpu, 31);
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[display] GetDeviceCaps SDL mode failed: %s", SDL_GetError());
        return 0;
    }
    if (index == 12) // BITSPIXEL: the only capability requested by Modern startup.
    {
        int bits = SDL_BITSPERPIXEL(mode->format);
        if (bits == 15) bits = 16; // Win32 BITSPIXEL treats 15bpp storage as 16bpp.
        NFS_DIAGNOSTIC(SDL_Log("[display] SDL desktop=%dx%d format=%s; GetDeviceCaps(BITSPIXEL)=%d",
                               mode->w, mode->h, SDL_GetPixelFormatName(mode->format), bits));
        return bits;
    }
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[display] GetDeviceCaps unsupported index=%d", index);
    kernel32::SetLastError(app, cpu, 50);
    return 0;
}

HGDIOBJ GetStockObject(WinApplication* app, x86::CPU& cpu, int i)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(i);
    return 0xffffffff;
}

}}
