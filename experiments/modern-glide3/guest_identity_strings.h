#pragma once
#include "backend_profile.h"
#include <lib/winapp.h>
#include <memory>
#include <cstring>

namespace driver_glide3 {
// Immutable-by-contract guest strings, independent of Init/Shutdown generations.
// Library/application lifetime; never return native C-string addresses.
class GuestIdentityStrings {
    static constexpr uint32_t SlotBytes=128;
    std::unique_ptr<win32::MemMap> storage;
public:
    uint32_t get(win32::WinApplication& app,uint32_t selector) {
        if(!storage) {
            storage=std::make_unique<win32::MemMap>(SlotBytes*6);
            std::memset(&app.getMemory<char>(storage->getBlockStart()),0,storage->getBlockSize());
            for(unsigned i=0;i<6;++i) {
                const char* text=BackendIdentity::strings[i];
                // Padding also permits the pinned CRT's word-at-a-time reads.
                NFS2_ASSERT(std::strlen(text)<SlotBytes-16);
                std::strcpy(&app.getMemory<char>(storage->getBlockStart()+i*SlotBytes),text);
            }
        }
        return storage->getBlockStart()+BackendIdentity::stringIndex(selector)*SlotBytes;
    }
};
}
