#ifndef LIB_SURFACE_H_
#define LIB_SURFACE_H_

#include <lib/winapp.h>
#include <lib/memmap.h>
#include <lib/videolayout.h>

struct SDL_Texture;

namespace win32
{

class Renderer;

class Surface : public GenericResource
{
public:
    Surface(Renderer* renderer, x86::reg32 bufferIndex);
    ~Surface();
    static Surface* createOffscreen(Renderer* renderer,const VideoLayout& layout);
    bool isOffscreen() const { return m_memory != nullptr; }
    VideoLayout layout() const;

    Renderer* getRenderer();
    x86::reg32 lock();
    void unlock();

private:
    Renderer*   m_renderer;
    x86::reg32  m_surfaceIndex;
    MemMap*     m_memory = nullptr;
    VideoLayout m_layout;
};

}

#endif

