#pragma once
#include <cstdint>
namespace driver_glide3 {
// The existing before-unlock/unmark hook retires owner/FS before VM handoff.
// Therefore an extant same-thread epoch is an ownership proof, never a cached
// arbitrary guest-pointer validation. Entry/retirement still check the real VM.
template<class FullCheck> bool epochOwnershipHeld(bool enabled,uint64_t owner,uint64_t current,
        uint32_t storedFS,uint32_t fs,bool contextOwner,FullCheck&& full,bool& reused){
    reused=enabled && owner && owner==current;
    return reused ? storedFS==fs && contextOwner : full();
}
}
