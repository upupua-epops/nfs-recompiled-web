#pragma once

#include "headless_observer.h"
#include <lib/window.h>
#include <winapi/kernel32.h>
#include <winapi/user32.h>
#include <winapi/wrapper.h>

#include <cstring>
#include <limits>

namespace frdprobe::logical {
using win32::WinApplication;
constexpr uint32_t gameWindow = 0x9f3d24;
constexpr uint32_t styleIndex = uint32_t(-16);
constexpr uint32_t noSize = 1, noMove = 2, noZOrder = 4, noActivate = 0x10;

struct Window final : win32::GenericResource {
    uint32_t style;
    int32_t x, y, w, h;
    bool foreground = false, active = false;

    Window(uint32_t s, int32_t left, int32_t top, int32_t width, int32_t height)
        : style(s), x(left), y(top), w(width), h(height) {}
};

inline Window* lookup(WinApplication* app, uint32_t hwnd)
{
    return dynamic_cast<Window*>(app->getResource(hwnd));
}

inline uint32_t arg(WinApplication* app, x86::CPU& cpu, unsigned index)
{
    const uint32_t address = cpu.esp + 4 * (index + 1);
    if (!win32::MemMap::containsRange(address, 4))
        headless::unavailable(app, cpu, "unmapped logical USER32 argument");
    return app->getMemory<uint32_t>(address);
}

template<class T> auto output(WinApplication* app, x86::CPU& cpu, unsigned index)
{
    const auto address = arg(app, cpu, index);
    if (!address || !win32::MemMap::containsRange(address, sizeof(T)))
        headless::unavailable(app, cpu, "unmapped logical USER32 output");
    return app->getMemory<T>(address);
}

inline void result(WinApplication* app, x86::CPU& cpu, unsigned words, uint32_t value, uint32_t error = 0)
{
    if (error) win32::kernel32::SetLastError(app, cpu, error);
    cpu.eax = value;
    cpu.esp += 4 * (words + 1);
}

inline bool fitsLong(int64_t v)
{
    return v >= std::numeric_limits<int32_t>::min() && v <= std::numeric_limits<int32_t>::max();
}

inline void create(WinApplication* app, x86::CPU& cpu)
{
    const auto className = arg(app, cpu, 1), title = arg(app, cpu, 2), style = arg(app, cpu, 3);
    const int32_t x = arg(app, cpu, 4), y = arg(app, cpu, 5), w = arg(app, cpu, 6), h = arg(app, cpu, 7);
    // The audited EA popup is borderless in the web path and has no menu/parent.
    if (className != uint32_t(app->getMemory<uint32_t>(0x5612a0)) ||
        title != uint32_t(app->getMemory<uint32_t>(0x5612a4)) ||
        !win32::MemMap::containsRange(className, sizeof("NFS3CLASS")) ||
        std::memcmp(&app->getMemory<char>(className), "NFS3CLASS", sizeof("NFS3CLASS")) ||
        app->getMemory<uint32_t>(gameWindow) || win32::Window::getMessageHandler() != 0x4cd2d0 ||
        !(style & 0x80000000u) || (style & 0x00c00000u) || w <= 0 || h <= 0 ||
        arg(app, cpu, 0) != 8 || arg(app, cpu, 8) || arg(app, cpu, 9) ||
        !arg(app, cpu, 10) || arg(app, cpu, 10) != uint32_t(app->getMemory<uint32_t>(0x9f3d48)) || arg(app, cpu, 11))
        headless::unavailable(app, cpu, "logical CreateWindowExA outside the audited EA popup");
    const auto hwnd = app->allocateResource(new Window(style, x, y, w, h));
    std::printf("[logical-window-create] hwnd=0x%x site=0x4cd46e class=NFS3CLASS wndproc=0x4cd2d0 style=0x%x origin=%d,%d size=%dx%d\n",
                uint32_t(hwnd), style, x, y, w, h);
    result(app, cpu, 12, hwnd);
}

inline void getStyle(WinApplication* app, x86::CPU& cpu)
{
    const auto hwnd = arg(app, cpu, 0);
    auto* window = lookup(app, hwnd);
    if (!window) return result(app, cpu, 2, 0, 1400);
    if (arg(app, cpu, 1) != styleIndex) return result(app, cpu, 2, 0, 87);
    std::printf("[logical-window-style] hwnd=0x%x style=0x%x\n", hwnd, window->style);
    result(app, cpu, 2, window->style);
}

inline void position(WinApplication* app, x86::CPU& cpu)
{
    const auto hwnd = arg(app, cpu, 0);
    auto* window = lookup(app, hwnd);
    if (!window) return result(app, cpu, 7, 0, 1400);
    const uint32_t flags = arg(app, cpu, 6);
    if ((flags & ~(noSize|noMove|noZOrder|noActivate)) || (flags & (noZOrder|noActivate)) != (noZOrder|noActivate))
        headless::unavailable(app, cpu, "logical SetWindowPos would affect focus or Z-order");
    const int32_t w = (flags & noSize) ? window->w : int32_t(arg(app, cpu, 4));
    const int32_t h = (flags & noSize) ? window->h : int32_t(arg(app, cpu, 5));
    const int32_t x = (flags & noMove) ? window->x : int32_t(arg(app, cpu, 2));
    const int32_t y = (flags & noMove) ? window->y : int32_t(arg(app, cpu, 3));
    if (w <= 0 || h <= 0 || !fitsLong(int64_t(x) + w) || !fitsLong(int64_t(y) + h))
        return result(app, cpu, 7, 0, 87);
    window->x = x;
    window->y = y;
    window->w = w;
    window->h = h;
    std::printf("[logical-window-position] hwnd=0x%x flags=0x%x origin=%d,%d client=%dx%d\n", hwnd, flags, x, y, w, h);
    result(app, cpu, 7, 1);
}

inline void clientRect(WinApplication* app, x86::CPU& cpu)
{
    auto* window = lookup(app, arg(app, cpu, 0));
    if (!window) return result(app, cpu, 2, 0, 1400);
    output<win32::RECT>(app, cpu, 1) = win32::RECT{0, 0, window->w, window->h};
    result(app, cpu, 2, 1);
}

inline void clientToScreen(WinApplication* app, x86::CPU& cpu)
{
    auto* window = lookup(app, arg(app, cpu, 0));
    if (!window) return result(app, cpu, 2, 0, 1400);
    auto destination = output<win32::POINT>(app, cpu, 1);
    const win32::POINT point = destination;
    const auto x = int64_t(window->x) + point.x, y = int64_t(window->y) + point.y;
    if (!fitsLong(x) || !fitsLong(y)) return result(app, cpu, 2, 0, 87);
    destination = win32::POINT{int32_t(x), int32_t(y)};
    result(app, cpu, 2, 1);
}

inline void activate(WinApplication* app, x86::CPU& cpu)
{
    const auto hwnd = arg(app, cpu, 0);
    auto* window = lookup(app, hwnd);
    if (!window) return result(app, cpu, 1, 0, 1400);
    const auto previous = window->active ? hwnd : 0;
    window->active = true;
    result(app, cpu, 1, previous);
}

inline void foreground(WinApplication* app, x86::CPU& cpu)
{
    auto* window = lookup(app, arg(app, cpu, 0));
    if (!window) return result(app, cpu, 1, 0, 1400);
    window->foreground = true;
    result(app, cpu, 1, 1);
}

inline void destroy(WinApplication* app, x86::CPU& cpu)
{
    const auto hwnd = arg(app, cpu, 0);
    if (!lookup(app, hwnd)) return result(app, cpu, 1, 0, 1400);
    app->freeResource(hwnd);
    std::printf("[logical-window-destroy] hwnd=0x%x registered=%u\n", hwnd, unsigned(app->getResource(hwnd)!=nullptr));
    result(app, cpu, 1, 1);
}

inline void bind(WinApplication& app)
{
    app.replaceMethod(0x400aa2, {"logical CreateWindowExA", create});
    app.replaceMethod(0x400ab7, {"logical GetWindowLongA", getStyle});
    app.replaceMethod(0x400ac4, {"logical SetWindowPos", position});
    app.replaceMethod(0x400ab0, {"logical GetClientRect", clientRect});
    app.replaceMethod(0x400aa1, {"logical ClientToScreen", clientToScreen});
    app.replaceMethod(0x400ac0, {"logical SetActiveWindow", activate});
    app.replaceMethod(0x400ac3, {"logical SetForegroundWindow", foreground});
    app.replaceMethod(0x400aab, {"logical DestroyWindow", destroy});
}
}
