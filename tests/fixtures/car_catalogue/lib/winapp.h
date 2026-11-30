#pragma once

#include <cstdint>
#include <map>

namespace win32 {

struct MemMap {
    static bool containsRange(uint32_t address, uint32_t size)
    {
        return address >= 0x400000 && uint64_t(address) + size <= 0xb82000;
    }
};

// Sparse guest fields for the result adapter. No game resources or platform imports.
struct WinApplication {
    template<class T>
    T& getMemory(uint32_t address)
    {
        static std::map<uint32_t, T> fields;
        return fields[address];
    }
};

}
