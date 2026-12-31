#ifdef NFS_GLIDE3_RACE_PERFORMANCE
#include "range_witness.h"
#endif
#include <lib/diagnostic_logging.h>
#include <lib/webperformance.h>
#include <lib/memmap.h>
#include <SDL3/SDL.h>
#include <algorithm>
#include <vector>
#ifdef _WIN32
# include <windows.h>
#else
# include <sys/mman.h>
#endif
#include <lib/mutex.h>
#include <cstdlib>
#if defined(__EMSCRIPTEN__)
#include <atomic>
#include <cerrno>
#include <cstdio>
#endif

namespace win32
{

#ifdef NFS_MODERN_ADDON_MEMORY
// An 80 MiB EA heap with the same 32 MiB of dynamic mapping headroom as stock.
static constexpr x86::reg32 s_simulatedMemory = 112*1024*1024;
#else
static constexpr x86::reg32 s_simulatedMemory = 64*1024*1024;
#endif

x86::reg8* MemMap::s_memory = nullptr;
x86::reg8* MemMap::s_blocks = nullptr;
x86::reg32 MemMap::s_blockCount = 0;
x86::reg32 MemMap::s_blockSize = 0;
x86::reg32 MemMap::s_sectionSize = 0;
x86::reg32 MemMap::s_addressOffset = 0;
Mutex*     MemMap::s_lock = nullptr;
std::vector<MemMap*> MemMap::s_memMaps;
std::vector<Section> MemMap::s_sections;


static void* alloc(x86::reg32 size)
{
#ifdef _WIN32
    return VirtualAlloc(0, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#else
    void* p = mmap(nullptr, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, 0, 0);
    NFS2_ASSERT(p != MAP_FAILED);
    return p;
#endif
}

static void dealloc(void* mem, x86::reg32 size)
{
#ifdef _WIN32
    NFS2_USE(size);
    VirtualFree(mem, 0, MEM_RELEASE);
#else
    munmap(mem, size);
#endif
}

static void protect(void* mem, x86::reg32 size, bool read, bool write)
{
#ifdef _WIN32
    NFS2_USE(mem);
    NFS2_USE(size);
    NFS2_USE(read);
    NFS2_USE(write);
#else
    int protection = PROT_NONE;
    if (read)
        protection |= PROT_READ;
    if (write)
        protection |= PROT_WRITE;
    uintptr_t addr = reinterpret_cast<uintptr_t>(mem);
    uintptr_t alignedAddr = addr & ~uintptr_t(4095);
    x86::reg32 alignedSize = ((addr - alignedAddr) + size + 4095) & ~4095u;
    webperf::add(webperf::MemoryProtectCalls);
    int ret = mprotect(reinterpret_cast<void*>(alignedAddr), alignedSize, protection);
#if defined(__EMSCRIPTEN__) && NFS_DIAGNOSTICS
    static std::atomic<bool> described{false};
    if(!described.exchange(true))std::fprintf(stderr,
        "[memory-host-protection] caller=MemMap::protect SDK-mprotect address=%p bytes=%u requested=0x%x return=%d; installed SDK syscall stub does NOT enforce host permissions; allocation lifetime is tracked separately; Win32 VirtualProtect remains an explicit unsupported contract\n",
        reinterpret_cast<void*>(alignedAddr),unsigned(alignedSize),protection,ret);
#endif
#if defined(__EMSCRIPTEN__) && defined(NFS_WEB_DIAGNOSTICS) && NFS_DIAGNOSTICS
    const int resultErrno = errno;
    static std::atomic<unsigned> reports{0};
    if (reports.fetch_add(1, std::memory_order_relaxed) < 16 || ret != 0)
    {
        std::fprintf(stderr, "[memory] mprotect address=%p size=%u prot=0x%x return=%d errno=%d (errno meaningful only on failure)\n",
                     reinterpret_cast<void*>(alignedAddr), unsigned(alignedSize), protection, ret, resultErrno);
    }
    errno = resultErrno;
#endif
    if (ret != 0) {
        webperf::add(webperf::MemoryProtectFailures);
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "mprotect failed: return=%d address=%p size=%u", ret, mem, unsigned(size));
    }
    NFS2_ASSERT(ret == 0);
#endif
}

MemMap::MemMap(x86::reg32 size)
    : MemMap(size, false)
{
}

MemMap* MemMap::tryAllocate(x86::reg32 size)
{
    auto* result = new MemMap(size, true);
    if (result->m_block == x86::reg32(-1))
    {
        delete result;
        return nullptr;
    }
    return result;
}

MemMap::MemMap(x86::reg32 size, bool allowFailure)
    :   m_block(x86::reg32(-1))
    ,   m_blockCount(0)
{
    if (!size || size > s_simulatedMemory)
    {
        NFS2_ASSERT(allowFailure);
        return;
    }
    m_blockCount = (size + 4095) / 4096;
    s_lock->lock();
    for (x86::reg32 b = 0; b <= s_blockCount - m_blockCount; /* nothing */)
    {
        bool success = true;
        for (x86::reg32 s = b; s < b + m_blockCount; ++s)
        {
            if (s_blocks[s])
            {
                success = false;
                b = s + 1;
                break;
            }
        }
        if (success)
        {
            m_block = b;
            break;
        }
    }
    if (m_block == x86::reg32(-1))
    {
        s_lock->unlock();
        NFS2_ASSERT(allowFailure);
        return;
    }
    for (x86::reg32 s = m_block; s < m_block + m_blockCount; ++s)
    {
        s_blocks[s] = 1;
    }
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
    glide_batch::rangeEpoch.fetch_add(1,std::memory_order_release);
#endif
    s_memMaps.push_back(this);
    s_lock->unlock();
    protect(s_memory + s_sectionSize + s_blockSize + m_block * 4096, m_blockCount*4096, true, true);
    NFS2_ASSERT(m_block != x86::reg32(-1));
}

MemMap::~MemMap()
{
    if (m_block == x86::reg32(-1)) return;
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
    glide_batch::rangeEpoch.fetch_add(1,std::memory_order_release);
#endif
    protect(s_memory + s_sectionSize + s_blockSize + m_block * 4096, m_blockCount*4096, false, false);
    s_lock->lock();
    for (std::vector<MemMap*>::iterator it = s_memMaps.begin(); it != s_memMaps.end(); ++it)
    {
        if (*it == this)
        {
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
            glide_batch::rangeEpoch.fetch_add(1,std::memory_order_release);
#endif
            s_memMaps.erase(it);
            break;
        }
    }
    for (x86::reg32 s = m_block; s < m_block + m_blockCount; ++s)
    {
        s_blocks[s] = 0;
    }
    s_lock->unlock();
}

MemMap* MemMap::findBlock(x86::reg32 memIndex)
{
    NFS2_ASSERT(memIndex >= s_addressOffset);
    NFS2_ASSERT(memIndex < s_addressOffset + s_simulatedMemory);
    MemMap* result = nullptr;
    s_lock->lock();
    for (std::vector<MemMap*>::iterator it = s_memMaps.begin(); it != s_memMaps.end(); ++it)
    {
        if ((*it)->getBlockStart() <= memIndex && (*it)->getBlockStart() + (*it)->getBlockSize() > memIndex)
        {
            NFS2_ASSERT(!result);
            result = *it;
            break;
        }
    }
    s_lock->unlock();
    return result;
}

bool MemMap::containsRange(x86::reg32 address, x86::reg32 size)
{
    if (!s_lock || !size || uint64_t(address) + size > (uint64_t(1) << 32))
        return false;
    const uint64_t end = uint64_t(address) + size;
    bool found = false;
    s_lock->lock();
    for (const auto* map : s_memMaps)
        if (address >= map->getBlockStart() &&
            end <= uint64_t(map->getBlockStart()) + map->getBlockSize())
        { found = true; break; }
    if (!found)
        for (const auto& section : s_sections)
            if (address >= section.baseAddress &&
                end <= uint64_t(section.baseAddress) + section.size)
            { found = true; break; }
    s_lock->unlock();
    return found;
}

uint32_t MemMap::containsRanges(const x86::reg32* addresses, unsigned count, x86::reg32 size,
                                RangeLockTiming timing)
{
    if(!s_lock || !addresses || !size || !count || count>32)return 0;
    uint32_t eligible=0,found=0;
    for(unsigned i=0;i<count;++i)
        if(uint64_t(addresses[i])+size<=(uint64_t(1)<<32))eligible|=uint32_t(1)<<i;
    if(!eligible)return 0;
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
    const auto mode=glide_batch::active;
    const bool useWitness=mode && mode!=5 && eligible==7 && count==3 && timing==RangeLockTiming::Always;
    bool verifyWitness=false;
    if(useWitness){
        const auto epoch=glide_batch::rangeEpoch.load(std::memory_order_acquire);
        auto& witness=glide_batch::ranges;
        witness.refresh(epoch);
        bool covered=true;
        for(unsigned i=0;i<3;++i)
            covered=covered && witness.covers(addresses[i],uint64_t(addresses[i])+size);
        if(covered && glide_batch::rangeEpoch.load(std::memory_order_acquire)==epoch){
            ++glide_batch::metrics.rangeHits;
            if(!(mode&8))return eligible;
            verifyWitness=true;
        }else ++glide_batch::metrics.rangeMisses;
    }
#endif
    if(timing==RangeLockTiming::Sampled)s_lock->lockSampledResource();
    else s_lock->lock();
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
    if(useWitness)glide_batch::ranges.refresh(glide_batch::rangeEpoch.load(std::memory_order_relaxed));
#endif
    auto accept=[&](unsigned i,uint64_t base,uint64_t bytes){
        if(addresses[i]<base || uint64_t(addresses[i])+size>base+bytes)return false;
        // Nearby vertices usually share this mapping. Reuse the result only
        // during this same lock, with each complete interval checked again.
        for(unsigned j=i;j<count;++j)
            if((eligible&(uint32_t(1)<<j)) && addresses[j]>=base && uint64_t(addresses[j])+size<=base+bytes)
                found|=uint32_t(1)<<j;
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
        if(useWitness)glide_batch::ranges.remember(base,base+bytes);
#endif
        return true;
    };
    for(unsigned i=0;i<count;++i){
        if(!(eligible&(uint32_t(1)<<i)) || (found&(uint32_t(1)<<i)))continue;
        bool accepted=false;
        for(const auto* map:s_memMaps)if(accept(i,map->getBlockStart(),map->getBlockSize())){accepted=true;break;}
        if(!accepted)for(const auto& section:s_sections)if(accept(i,section.baseAddress,section.size))break;
    }
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
    if(verifyWitness){
        ++glide_batch::metrics.rangeChecks;
        if(found!=eligible){
            ++glide_batch::metrics.rangeMismatches;
            std::fputs("[glide-batch-mismatch] reused mapping bounds diverged from locked lookup\\n",stderr);
            std::abort();
        }
    }
#endif
    s_lock->unlock();
    return found;
}

x86::reg8* MemMap::init(x86::reg32 baseAddress, const std::vector<Section>& sections)
{
#ifdef NFS_MODERN_ADDON_MEMORY
    NFS_DIAGNOSTIC(SDL_Log("[vehicle-addon-memory] dynamicMappingBytes=%u pageBytes=4096", unsigned(s_simulatedMemory)));
#endif
    s_blockCount = s_simulatedMemory / 4096;
    s_blockSize = (s_blockCount + 4095) & ~4095u;
    x86::reg32 maxEnd = 0;
    for (std::vector<Section>::const_iterator it = sections.begin(); it != sections.end(); ++it)
    {
        x86::reg32 end = it->baseAddress + it->size;
        if (end > maxEnd)
            maxEnd = end;
    }
    s_sectionSize = (maxEnd + 4095) & ~4095u;
    s_memory = reinterpret_cast<x86::reg8*>(alloc(s_simulatedMemory+s_blockSize+s_sectionSize));
    s_blocks = s_memory + s_sectionSize;
    s_addressOffset = s_sectionSize + s_blockSize;
    protect(s_blocks, s_blockCount, true, true);
    for (std::vector<Section>::const_iterator it = sections.begin(); it != sections.end(); ++it)
    {
        NFS2_ASSERT(it->baseAddress >= baseAddress);
        NFS2_ASSERT(it->baseAddress + it->size <= s_sectionSize);
        protect(s_memory + it->baseAddress, it->size, true, true);
        if (it->data)
        {
            memcpy(s_memory + it->baseAddress, it->data, it->size);
        }
    }
    s_lock = new Mutex("MemMap");
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
    glide_batch::rangeEpoch.fetch_add(1,std::memory_order_release);
#endif
    s_sections = sections;
    return s_memory;
}

void MemMap::fini()
{
    std::vector<MemMap*> memMapsCopy(s_memMaps);
    for (std::vector<MemMap*>::iterator it = memMapsCopy.begin(); it != memMapsCopy.end(); ++it)
    {
        delete *it;
    }
    NFS2_ASSERT(s_memMaps.empty());
#ifdef NFS_GLIDE3_RACE_PERFORMANCE
    glide_batch::rangeEpoch.fetch_add(1,std::memory_order_release);
#endif
    s_sections.clear();
    dealloc(s_memory, s_simulatedMemory + s_blockSize + s_sectionSize);
    s_memory = nullptr;
    s_blocks = nullptr;
    s_blockCount = 0;
    s_blockSize = 0;
    s_sectionSize = 0;
    s_addressOffset = 0;
    delete s_lock;
    s_lock = nullptr;
}

void MemMap::fillDebugGraph(x86::reg16* graph)
{
    s_lock->lock();
    const x86::reg32 blocksPerPixel = (s_blockCount+639)/640;
    for (x86::reg32 b = 0; b < s_blockCount; b += blocksPerPixel)
    {
        x86::reg16 c = 0;
        for (x86::reg32 b1 = b; b1 < std::min(b+blocksPerPixel, s_blockCount); ++b1)
        {
            if (s_blocks[b1])
                c++;
        }
        x86::reg16 r = (0x1f*c/blocksPerPixel) << (5+6);
        x86::reg16 g = (0x3f*(blocksPerPixel-c)/blocksPerPixel) << 5;
        graph[b/blocksPerPixel + 640*0] = r|g;
        graph[b/blocksPerPixel + 640*1] = r|g;
        graph[b/blocksPerPixel + 640*2] = r|g;
    }
    s_lock->unlock();
}

void MemMap::fillDebugGraph(x86::reg32* graph)
{
    s_lock->lock();
    const x86::reg32 blocksPerPixel = (s_blockCount+639)/640;
    for (x86::reg32 b = 0; b < s_blockCount; b += blocksPerPixel)
    {
        x86::reg16 c = 0;
        for (x86::reg32 b1 = b; b1 < std::min(b+blocksPerPixel, s_blockCount); ++b1)
        {
            if (s_blocks[b1])
                c++;
        }
        x86::reg32 r = (0xff*c/blocksPerPixel) << 24;
        x86::reg32 g = (0xff*(blocksPerPixel-c)/blocksPerPixel) << 16;
        graph[b/blocksPerPixel + 640*0] = r|g;
        graph[b/blocksPerPixel + 640*1] = r|g;
        graph[b/blocksPerPixel + 640*2] = r|g;
    }
    s_lock->unlock();
}

}
