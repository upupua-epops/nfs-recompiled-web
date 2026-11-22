#ifndef LIB_MEMMAP_H
#define LIB_MEMMAP_H

#include <x86.h>
#include <vector>

namespace win32
{

class Mutex;

struct Section
{
    const x86::reg8*    data;
    x86::reg32          baseAddress;
    x86::reg32          size;
};

class MemMap
{
public:
    MemMap(x86::reg32 size);
    ~MemMap();

    x86::reg32 getBlockStart() const  { return s_addressOffset + m_block * 4096; }
    x86::reg32 getBlockSize() const   { return m_blockCount * 4096; }

    static x86::reg8* init(x86::reg32 baseAddress, const std::vector<Section>& sections);
    static void fini();
    static MemMap* findBlock(x86::reg32 memIndex);
    // Checked allocation for APIs whose contract reports exhaustion to guests.
    static MemMap* tryAllocate(x86::reg32 size);
    // Validate one live mapping without asserting on untrusted API arguments.
    // This checks allocation ownership, not read/write/execute permissions.
    static bool containsRange(x86::reg32 address, x86::reg32 size);
    // Independent equal-size ranges, bit i reports address[i]. Never merge
    // adjacent allocations. One transient locked snapshot; no retained cache.
    enum class RangeLockTiming { Always, Sampled };
    static uint32_t containsRanges(const x86::reg32* addresses, unsigned count, x86::reg32 size,
                                   RangeLockTiming timing = RangeLockTiming::Always);

    static void fillDebugGraph(x86::reg16* graph);
    static void fillDebugGraph(x86::reg32* graph);
private:
    MemMap(x86::reg32 size, bool allowFailure);
    x86::reg32 m_block;
    x86::reg32 m_blockCount;

private:
    static x86::reg8*           s_memory;
    static x86::reg8*           s_blocks;
    static x86::reg32           s_blockCount;
    static x86::reg32           s_blockSize;
    static x86::reg32           s_sectionSize;
    static x86::reg32           s_addressOffset;
    static Mutex*               s_lock;
    static std::vector<MemMap*> s_memMaps;
    static std::vector<Section> s_sections;
};

}

#endif // MEMMAP_H
