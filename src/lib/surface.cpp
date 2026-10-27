#include <lib/surface.h>
#include <lib/renderer.h>

namespace win32
{

Surface::Surface(Renderer* renderer, x86::reg32 bufferIndex)
    :   m_renderer(renderer)
    ,   m_surfaceIndex(bufferIndex)
{
}

Surface::~Surface()
{
    delete m_memory;
}

Surface* Surface::createOffscreen(Renderer* renderer,const VideoLayout& layout)
{
    VideoLayout checked;
    if (!VideoLayout::checked(layout.width,layout.height,layout.bits,checked)) return nullptr;
    auto* memory=MemMap::tryAllocate(checked.frameBytes);
    if (!memory) return nullptr;
    auto* surface=new Surface(renderer,0);
    surface->m_memory=memory; surface->m_layout=checked;
    return surface;
}

VideoLayout Surface::layout() const { return m_memory ? m_layout : m_renderer->layout(); }

Renderer* Surface::getRenderer()
{
    return m_renderer;
}

x86::reg32 Surface::lock()
{
    return m_memory ? m_memory->getBlockStart() : m_renderer->lock(m_surfaceIndex);
}

void Surface::unlock()
{
    if (!m_memory) m_renderer->unlock(m_surfaceIndex);
}

}
