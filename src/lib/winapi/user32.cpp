#include <winapi/user32.h>
#include <x86.h>
#include <lib/window.h>
#include <cctype>
#include <limits>
#include <SDL3/SDL.h>
#include <lib/webdiagnostics.h>
#include <lib/displaycontext.h>
#include <winapi/kernel32.h>
#include <lib/pauseaudit.h>

namespace win32 { namespace user32
{

BOOL AdjustWindowRect(WinApplication* app, x86::CPU& cpu,
                      LPRECT lpRect, DWORD dwStyle, BOOL bMenu)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(dwStyle); // The canvas window has no non-client decoration.
    if (!lpRect) { kernel32::SetLastError(app, cpu, 87); return false; }
    if (bMenu) { kernel32::SetLastError(app, cpu, 50); return false; }
    return true;
}

HDC BeginPaint(WinApplication* app, x86::CPU& cpu,
               HWND hWnd, LPPAINTSTRUCT lpPaint)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
    NFS2_USE(lpPaint);
    NFS2_ASSERT(false);
    return x86::reg32(-1);
}

LRESULT CallNextHookEx(WinApplication* app, x86::CPU& cpu,
                       HHOOK  hhk, int nCode, WPARAM wParam, LPARAM lParam)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hhk);
    NFS2_USE(nCode);
    NFS2_USE(wParam);
    NFS2_USE(lParam);
    NFS2_ASSERT(false);
    return 0;
}

x86::reg32 CharUpperA(WinApplication* app, x86::CPU& cpu,
                      LPSTR lpsz)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    for (char* c = lpsz; *c; ++c)
        *c = char(toupper(*c));
    return app->getMemory<x86::reg32>(cpu.esp + 4);
}

DWORD CharUpperBuffA(WinApplication* app, x86::CPU& cpu,
                     LPSTR lpsz, DWORD cchLength)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    for (x86::reg32 i = 0; i < cchLength; ++i)
    {
        lpsz[i] = char(toupper(lpsz[i]));
    }
    return cchLength;
}

BOOL ClientToScreen(WinApplication* app, x86::CPU& cpu,
                    HWND hWnd, LPPOINT lpPoint)
{
    auto* window = dynamic_cast<Window*>(app->getResource(hWnd));
    if (!window) { kernel32::SetLastError(app, cpu, 1400); return false; }
    if (!lpPoint) { kernel32::SetLastError(app, cpu, 87); return false; }
    const auto origin = window->clientOrigin();
    const int64_t x = int64_t(origin.x) + lpPoint->x;
    const int64_t y = int64_t(origin.y) + lpPoint->y;
    if (x < std::numeric_limits<LONG>::min() || x > std::numeric_limits<LONG>::max() ||
        y < std::numeric_limits<LONG>::min() || y > std::numeric_limits<LONG>::max())
    { kernel32::SetLastError(app, cpu, 87); return false; }
    lpPoint->x = LONG(x); lpPoint->y = LONG(y);
    return true;
}

HWND CreateWindowExA(WinApplication* app, x86::CPU& cpu,
                     DWORD dwExStyle, LPCSTR lpClassName, LPCSTR lpWindowName, DWORD dwStyle,
                     int X, int Y, int nWidth, int nHeight, HWND hWndParent, HMENU hMenu,
                     HINSTANCE hInstance, LPVOID lpParam)
{
    NFS2_USE(cpu);
    NFS2_USE(dwExStyle);
    NFS2_USE(lpClassName);
    NFS2_USE(dwStyle);
    NFS2_USE(hWndParent);
    NFS2_USE(hMenu);
    NFS2_USE(hInstance);
    NFS2_USE(lpParam);
    win32::Window* window = new win32::Window(lpWindowName, X, Y, nWidth, nHeight);
    return app->allocateResource(window);
}

HDDEDATA DdeClientTransaction(WinApplication* app, x86::CPU& cpu,
                              LPBYTE pData, DWORD cbData, HCONV hConv, HSZ hszItem,
                              UINT wFmt, UINT wType, DWORD dwTimeout, LPDWORD pdwResult)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(pData);
    NFS2_USE(cbData);
    NFS2_USE(hConv);
    NFS2_USE(hszItem);
    NFS2_USE(wFmt);
    NFS2_USE(wType);
    NFS2_USE(dwTimeout);
    NFS2_USE(pdwResult);
    NFS2_ASSERT(false);
    return -1;
}

HCONV DdeConnect(WinApplication* app, x86::CPU& cpu, DWORD idInst,
                 HSZ hszService, HSZ hszTopic, PCONVCONTEXT pCC)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(idInst);
    NFS2_USE(hszService);
    NFS2_USE(hszTopic);
    NFS2_USE(pCC);
    NFS2_ASSERT(false);
    return -1;
}

HSZ DdeCreateStringHandleA(WinApplication* app, x86::CPU& cpu,
                           DWORD idInst, LPCSTR psz, int iCodePage)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(idInst);
    NFS2_USE(psz);
    NFS2_USE(iCodePage);
    NFS2_ASSERT(false);
    return -1;
}

UINT DdeGetLastError(WinApplication* app, x86::CPU& cpu, DWORD idInst)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(idInst);
    NFS2_ASSERT(false);
    return -1;
}

UINT DdeInitializeA(WinApplication* app, x86::CPU& cpu, LPDWORD pidInst,
                    PFNCALLBACK pfnCallback, DWORD afCmd, DWORD ulRes)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(pidInst);
    NFS2_USE(pfnCallback);
    NFS2_USE(afCmd);
    NFS2_USE(ulRes);
    NFS2_ASSERT(false);
    return -1;
}

DWORD DdeQueryStringA(WinApplication* app, x86::CPU& cpu, DWORD idInst,
                      HSZ hsz, LPSTR psz, DWORD cchMax, int iCodePage)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(idInst);
    NFS2_USE(hsz);
    NFS2_USE(psz);
    NFS2_USE(cchMax);
    NFS2_USE(iCodePage);
    NFS2_ASSERT(false);
    return -1;
}

BOOL DdeUninitialize(WinApplication* app, x86::CPU& cpu, DWORD idInst)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(idInst);
    NFS2_ASSERT(false);
    return 0;
}

LRESULT DefWindowProcA(WinApplication* app, x86::CPU& cpu,
                       HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
    NFS2_USE(cpu);
    NFS2_USE(wParam);
    NFS2_USE(lParam);
    if (Msg == 0x0002)
    {
        app->freeResource(hWnd);
    }
    else
    {
        //NFS2_ASSERT(false);
    }
    return 0;
}

BOOL DestroyWindow(WinApplication* app, x86::CPU& cpu,
                   HWND hWnd)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
    Window::postMessage(hWnd, 0x0002, 0, 0);
    return 0;
}

LRESULT DispatchMessageA(WinApplication* app, x86::CPU& cpu,
                         const MSG *lpMsg)
{
    x86::reg32 handler = win32::Window::getMessageHandler();
    pauseaudit::key(14,lpMsg->message,lpMsg->wParam);
    cpu.esp -= 20;
    app->getMemory<x86::reg32>(cpu.esp + 16) = lpMsg->lParam;
    app->getMemory<x86::reg32>(cpu.esp + 12) = lpMsg->wParam;
    app->getMemory<x86::reg32>(cpu.esp + 8) = lpMsg->message;
    app->getMemory<x86::reg32>(cpu.esp + 4) = lpMsg->hWindow;
    app->getMemory<x86::reg32>(cpu.esp + 0) = handler;
    app->dynamic_call(handler, cpu);
    pauseaudit::key(15,lpMsg->message,lpMsg->wParam);
    return x86::sreg32(cpu.eax);
}

BOOL EndPaint(WinApplication* app, x86::CPU& cpu,
              HWND hWnd, const PAINTSTRUCT *lpPaint)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
    NFS2_USE(lpPaint);
    NFS2_ASSERT(false);
    return 0;
}

HWND FindWindowA(WinApplication* app, x86::CPU& cpu,
                 LPCSTR lpClassName, LPCSTR lpWindowName)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(lpClassName);
    NFS2_USE(lpWindowName);
    //NFS2_ASSERT(false);
    return 0;
}

SHORT GetAsyncKeyState(WinApplication* app, x86::CPU& cpu,
                       int vKey)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(vKey);
    //NFS2_ASSERT(false);
    return 0;
}

BOOL GetClientRect(WinApplication* app, x86::CPU& cpu,
                   HWND hWnd, LPRECT lpRect)
{
    auto* window = dynamic_cast<Window*>(app->getResource(hWnd));
    if (!window) { kernel32::SetLastError(app, cpu, 1400); return false; }
    if (!lpRect) { kernel32::SetLastError(app, cpu, 87); return false; }
    int width = 0, height = 0;
    if (!window->clientSize(width, height))
    {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "[geometry] GetClientRect SDL failure: %s", SDL_GetError());
        kernel32::SetLastError(app, cpu, 31); return false;
    }
    *lpRect = {0, 0, width, height};
    return true;
}

HWND GetDesktopWindow(WinApplication* app, x86::CPU& cpu)
{
    if (!app->desktopWindowHandle)
    {
        auto display = SDL_GetPrimaryDisplay();
        if (!display)
        {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[display] GetDesktopWindow failed: %s", SDL_GetError());
            kernel32::SetLastError(app, cpu, 31);
            return 0;
        }
        app->desktopWindowHandle = app->allocateResource(new DesktopWindow(display));
    }
    return app->desktopWindowHandle;
}

SHORT GetKeyState(WinApplication* app, x86::CPU& cpu,
                  int nVirtKey)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(nVirtKey);
    return 0;
}

int GetKeyboardType(WinApplication* app, x86::CPU& cpu,
                    int nTypeFlag)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    switch(nTypeFlag)
    {
    case 0:
    case 1:
    case 2:
        return 0;
    default:
        NFS2_ASSERT(false);
        return 0;
    }
}

BOOL GetMessageA(WinApplication* app, x86::CPU& cpu,
                 LPMSG lpMsg, HWND  hWnd, UINT  wMsgFilterMin, UINT  wMsgFilterMax)
{
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
    win32::Window* window = lpMsg->hWindow ? dynamic_cast<win32::Window*>(app->getResource(lpMsg->hWindow)) : nullptr;
    app->unlockContext(cpu);
    BOOL result = win32::Window::getMessage(cpu, lpMsg, window, wMsgFilterMin, wMsgFilterMax);
    pauseaudit::key(12,lpMsg->message,lpMsg->wParam);
    app->lockContext(cpu);
    pauseaudit::key(13,lpMsg->message,lpMsg->wParam);
    return result;
}

int GetSystemMetrics(WinApplication* app, x86::CPU& cpu,
                     int nIndex)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    switch(nIndex)
    {
    case 0: //SM_CXSCREEN
        return 800;
    case 1: //SM_CYSCREEN
        return 600;
    default:
        NFS2_ASSERT(false);
        return 0;
    }
}

HDC GetWindowDC(WinApplication* app, x86::CPU& cpu,
                HWND hWnd)
{
    if (!hWnd) hWnd = GetDesktopWindow(app, cpu);
    auto* desktop = dynamic_cast<DesktopWindow*>(app->getResource(hWnd));
    if (!desktop)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[display] GetWindowDC unsupported window=0x%x", hWnd);
        kernel32::SetLastError(app, cpu, 1400);
        return 0;
    }
    return app->allocateResource(new DisplayContext(desktop->display));
}

LONG GetWindowLongA(WinApplication* app, x86::CPU& cpu,
                    HWND hWnd, int nIndex)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
    NFS2_USE(nIndex);
    return 0;
}

BOOL IsIconic(WinApplication* app, x86::CPU& cpu,
              HWND hWnd)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
    return 0;
}

HICON LoadIconA(WinApplication* app, x86::CPU& cpu,
                HINSTANCE hInstance, LPCSTR lpIconName)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hInstance);
    NFS2_USE(lpIconName);
    return 0;
}

int MessageBoxA(WinApplication* app, x86::CPU& cpu,
                HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
#ifdef __EMSCRIPTEN__
    reportWebMessageBox(lpCaption, lpText, uType, cpu);
#else
    Uint32 type = 0;
    if (uType & 0x0001) type |= SDL_MESSAGEBOX_ERROR;
    if (uType & 0x0002) type |= SDL_MESSAGEBOX_WARNING;
    if (uType & 0x0000) type |= SDL_MESSAGEBOX_INFORMATION;
    SDL_ShowSimpleMessageBox(type, lpCaption, lpText, nullptr);
#endif
    // Keep the existing return convention. In particular, do not clear
    // cpu.terminate or skip the caller's fatal-error / ExitProcess path.
    return 0;
}

BOOL OffsetRect(WinApplication* app, x86::CPU& cpu,
                LPRECT lprc, int dx, int dy)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    lprc->left += dx;
    lprc->right += dx;
    lprc->top += dy;
    lprc->bottom += dy;
    return 1;
}

BOOL PostMessageA(WinApplication* app, x86::CPU& cpu,
                  HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    return win32::Window::postMessage(hWnd, Msg, wParam, lParam);
}

void PostQuitMessage(WinApplication* app, x86::CPU& cpu,
                     int nExitCode)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(nExitCode);
    win32::Window::postMessage(0, 0x0012, 0, 0);
}

BOOL PostThreadMessageA(WinApplication* app, x86::CPU& cpu,
                        DWORD idThread, UINT Msg, WPARAM wParam, LPARAM lParam)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(idThread);
    NFS2_USE(Msg);
    NFS2_USE(wParam);
    NFS2_USE(lParam);
    NFS2_ASSERT(false);
    return 0;
}

ATOM RegisterClassA(WinApplication* app, x86::CPU& cpu,
                    const WNDCLASSA *lpWndClass)
{
    NFS2_USE(cpu);
    win32::WindowClass* wClass = new win32::WindowClass(lpWndClass->wndProc);
    return app->allocateResource(wClass);
}

BOOL SendNotifyMessageA(WinApplication* app, x86::CPU& cpu,
                        HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
    NFS2_USE(Msg);
    NFS2_USE(wParam);
    NFS2_USE(lParam);
    NFS2_ASSERT(false);
    return 0;
}

HWND SetActiveWindow(WinApplication* app, x86::CPU& cpu,
                     HWND hWnd)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
    return 0;
}

HCURSOR SetCursor(WinApplication* app, x86::CPU& cpu,
                  HCURSOR hCursor)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hCursor);
    return 0;
}

BOOL SetCursorPos(WinApplication* app, x86::CPU& cpu,
                  int X, int Y)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(X);
    NFS2_USE(Y);
    NFS2_ASSERT(false);
    return 0;
}

BOOL SetForegroundWindow(WinApplication* app, x86::CPU& cpu,
                         HWND hWnd)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
    return 1;
}

BOOL SetWindowPos(WinApplication* app, x86::CPU& cpu,
                  HWND hWnd, HWND hWndInsertAfter, int X, int Y, int cx, int cy, UINT uFlags)
{
    auto* window = dynamic_cast<Window*>(app->getResource(hWnd));
    if (!window) { kernel32::SetLastError(app, cpu, 1400); return false; }
#ifndef __EMSCRIPTEN__
    // This task implements the web virtual desktop, not native window placement.
    kernel32::SetLastError(app, cpu, 50); return false;
#endif
    constexpr UINT noSize = 1, noMove = 2, noZOrder = 4, noActivate = 0x10;
    constexpr UINT supported = noSize | noMove | noZOrder | noActivate;
    // Implement only borderless web-client geometry in the guest's virtual
    // desktop. Native Z-order, focus, decorations and async positioning are not
    // mapped to browser-window operations. Validate before changing any state.
    if ((uFlags & ~supported) || (uFlags & (noZOrder | noActivate)) != (noZOrder | noActivate))
    {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "[geometry] SetWindowPos unsupported flags=0x%x hwnd=0x%x; returning FALSE", uFlags, hWnd);
        kernel32::SetLastError(app, cpu, 50); return false;
    }
    NFS2_USE(hWndInsertAfter); // Win32 ignores this argument with NOZORDER.
    if (!(uFlags & noSize) && (cx <= 0 || cy <= 0))
    { kernel32::SetLastError(app, cpu, 87); return false; }
    if (!(uFlags & noSize) && !window->setClientSize(cx, cy))
    { kernel32::SetLastError(app, cpu, 31); return false; }
    if (!(uFlags & noMove)) window->setClientOrigin(X, Y);
    int width = 0, height = 0; window->clientSize(width, height);
    const auto origin = window->clientOrigin();
    static unsigned reports = 0;
    if (reports++ < 16)
        SDL_Log("[geometry] SetWindowPos virtual hwnd=0x%x request=%d,%d %dx%d flags=0x%x appliedOrigin=%d,%d client=%dx%d SDLmain=%d thread=%llu",
            hWnd, X, Y, cx, cy, uFlags, int(origin.x), int(origin.y), width, height,
            SDL_IsMainThread(), static_cast<unsigned long long>(SDL_GetCurrentThreadID()));
    return true;
}

HHOOK SetWindowsHookExA(WinApplication* app, x86::CPU& cpu,
                        int idHook, x86::reg32 lpfn, HINSTANCE hmod, DWORD dwThreadId)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(lpfn);
    NFS2_USE(hmod);
    NFS2_USE(dwThreadId);
    NFS2_ASSERT(idHook == 2);
    return 0;
}

int ShowCursor(WinApplication* app, x86::CPU& cpu,
               BOOL bShow)
{
    // TODO?
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(bShow);
    return 0;
}

BOOL ShowWindow(WinApplication* app, x86::CPU& cpu,
                HWND hWnd, int nCmdShow)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hWnd);
    NFS2_USE(nCmdShow);
    return 0;
}

BOOL SwapMouseButton(WinApplication* app, x86::CPU& cpu, BOOL fSwap)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(fSwap);
    return 0;
}

BOOL SystemParametersInfoA(WinApplication* app, x86::CPU& cpu,
                           UINT uiAction, UINT uiParam, PVOID pvParam, UINT  fWinIni)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(uiParam);
    NFS2_USE(fWinIni);
    switch(uiAction)
    {
    case 0x10: //SPI_GETSCREENSAVEACTIVE
    case 0x54: //SPI_GETPOWEROFFACTIVE
        *static_cast<x86::reg32*>(pvParam) = 0;
        break;
    default:
        NFS2_ASSERT(false);
    }
    return 1;
}

BOOL TranslateMessage(WinApplication* app, x86::CPU& cpu,
                      const MSG *lpMsg)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(lpMsg);
    return 0;
}

BOOL UnhookWindowsHookEx(WinApplication* app, x86::CPU& cpu,
                         HHOOK hhk)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(hhk);
    NFS2_ASSERT(false);
    return 0;
}

void keybd_event(WinApplication* app, x86::CPU& cpu,
                 BYTE bVk, BYTE bScan, DWORD dwFlags, ULONG_PTR dwExtraInfo)
{
    //NFS2_ASSERT(false);
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_USE(bVk);
    NFS2_USE(bScan);
    NFS2_USE(dwFlags);
    NFS2_USE(dwExtraInfo);
}

void wsprintfA(WinApplication* app, x86::CPU& cpu)
{
    NFS2_USE(app);
    NFS2_USE(cpu);
    NFS2_ASSERT(false);
}

}}
