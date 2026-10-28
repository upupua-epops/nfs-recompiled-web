#ifndef LIB_RENDERER_H_
#define LIB_RENDERER_H_

#include <lib/winapp.h>
#include <winapi/types.h>
#include <lib/memmap.h>
#include <lib/videolayout.h>

struct SDL_Renderer;
struct SDL_Texture;
struct SDL_Window;
#ifdef __EMSCRIPTEN__
#include <memory>
#endif

namespace win32
{

class Window;
class GlideRenderer;

class Renderer: public GenericResource
{
    friend class GlideRenderer;
public:
    Renderer(WinApplication* application, Window* window);
    ~Renderer();

    x86::reg32 lock(x86::reg32 index);
    void unlock(x86::reg32 index);

    void swap();
    bool setVideoMode(x86::reg32 w, x86::reg32 h, x86::reg32 bpp);
    // Call at the guest API boundary while its VM lock is still held.
    void traceNativeVideoMode() {
        if (m_reportProjection) { m_application->traceVideoMode(m_width,m_height); m_reportProjection=false; }
    }
    void updatePalette(x86::reg32 colorCount, const x86::reg32* colors);
    x86::reg32 getVideoMemorySize() const { return m_videoMemory->getBlockSize(); }

    x86::reg32 getWidth() const     { return m_width; }
    x86::reg32 getHeight() const    { return m_height; }
    x86::reg32 getDepth() const     { return m_depth; }
    VideoLayout layout() const { VideoLayout out; NFS2_ASSERT(VideoLayout::checked(m_width,m_height,m_depth,out)); return out; }

private: // friend class GlideRenderer
    void present();
    void setCurrent();
    void clearCurrent();

private:
    void update();
    x86::reg32 getFrontBuffer() const;
    x86::reg32 getBackBuffer() const;

private:
    WinApplication* m_application;
    Window*         m_window;
    SDL_Window*     m_sdlWindow;
    void*           m_renderer;
    unsigned int    m_texture;
#ifdef __EMSCRIPTEN__
    std::shared_ptr<void> m_webContext;
    unsigned int    m_presentProgram;
    unsigned int    m_presentVertexArray;
#endif
    MemMap*         m_videoMemory;
    x86::reg32      m_currentBuffer;
    x86::reg32      m_width;
    x86::reg32      m_height;
    x86::reg32      m_depth;
    x86::reg32      m_colorPalette[256];
    bool            m_reportPresentation = true;
    bool            m_reportProjection = true;
};

}

#endif
