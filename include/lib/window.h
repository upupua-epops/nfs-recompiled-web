#ifndef LIB_WINDOW_H_
#define LIB_WINDOW_H_

#include <lib/winapp.h>
#include <winapi/types.h>
#include <SDL3/SDL.h>
#ifdef __EMSCRIPTEN__
#include <memory>
#endif

namespace win32
{

extern Uint32 g_userEvent;
extern Uint32 g_userEvent1;
extern Uint32 g_userEvent2;
extern Uint32 g_wmCharEvent;

class WindowClass : public GenericResource
{
    friend class Window;
public:
    WindowClass(x86::reg32 windowProc);
    ~WindowClass();

private:
    x86::reg32 m_wndProc;
};

class Window : public GenericResource
{
    friend class Renderer;
public:
    Window(const char* title, int x, int y, int w, int h);
    ~Window();

    bool clientSize(int& width, int& height) const;
    bool setClientSize(int width, int height);
    POINT clientOrigin() const { return m_clientOrigin; }
    void setClientOrigin(int x, int y) { m_clientOrigin = {x, y}; }
#ifdef __EMSCRIPTEN__
    // Optional experimental renderer shares SDL's one context per canvas.
    std::shared_ptr<void> acquireWebContext();
    SDL_Window* nativeWindow() const { return m_window; }
#endif


    static x86::reg32 getMessage(const x86::CPU& cpu, MSG* result, Window* window, x86::reg32 filterMin, x86::reg32 msgMax);
    static x86::reg32 postMessage(x86::reg32 hWnd, x86::reg32 message, x86::reg32 wParam, x86::reg32 lParam);
    static x86::reg32 getMessageHandler();

private:
    SDL_Window*     m_window;
    POINT           m_clientOrigin; // Guest virtual desktop, independent of CSS/OS placement.
#ifdef __EMSCRIPTEN__
    std::weak_ptr<void> m_webContext;
#endif
};

}

#endif
