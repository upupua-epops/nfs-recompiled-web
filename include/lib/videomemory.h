#ifndef LIB_VIDEOMEMORY_H
#define LIB_VIDEOMEMORY_H
#include <lib/videolayout.h>
#include <lib/memmap.h>
#include <memory>

namespace win32 {
// Stage growth before committing a video mode. Destruction rolls back; no SDL/GL.
class VideoReservation {
public:
    bool prepare(const VideoLayout& layout,uint32_t currentBytes) {
        m_candidate.reset();
        VideoLayout checked;
        if (!VideoLayout::checked(layout.width,layout.height,layout.bits,checked)) return false;
        const uint64_t bytes=uint64_t(checked.bankBytes)*2;
        if (!bytes || bytes>VideoLayout::Capacity) return false;
        if (bytes<=currentBytes) return true;
        m_candidate.reset(MemMap::tryAllocate(uint32_t(bytes)));
        return bool(m_candidate);
    }
    void commit(MemMap*& active) {
        if (m_candidate) {delete active;active=m_candidate.release();}
    }
private:
    std::unique_ptr<MemMap> m_candidate;
};
}
#endif
