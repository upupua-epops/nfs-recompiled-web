#pragma once
#include <cassert>
#include <cstdint>
#include <vector>

// Explicit byte-addressed double. These tests never mount game storage.
namespace x86 { struct CPU; }
namespace win32 {
struct MemMap {
    static constexpr uint32_t size = 0xb83000;
    static bool containsRange(uint32_t address, uint32_t bytes) {
        return address >= 0x400000 && uint64_t(address) + bytes <= size;
    }
};
struct WinApplication {
    bool executionContextHeld(const x86::CPU&) const { return true; }
    std::vector<uint8_t> memory = std::vector<uint8_t>(MemMap::size);
    std::vector<uint32_t> tableAccesses;
    template<class T> T& getMemory(uint32_t address) {
        assert(uint64_t(address) + sizeof(T) <= memory.size());
        if (address >= 0xb7fffc && address <= 0xb80180)
            tableAccesses.push_back(address);
        return *reinterpret_cast<T*>(memory.data() + address);
    }
};
}
