#include <winapi/kernel32.h>
#include <algorithm>
#include <cstring>
#include <memory>
#include <mutex>

namespace win32 { namespace kernel32 {
namespace {
constexpr DWORD noSerialize = 1, generateExceptions = 4, zeroMemory = 8, inPlaceOnly = 16;
struct Allocation {
    std::unique_ptr<MemMap> memory;
    SIZE_T size;
};
class ProcessHeap : public GenericResource {
public:
    std::mutex mutex;
    std::map<x86::reg32, Allocation> allocations;
};
std::mutex heapCreation;
ProcessHeap* heapFor(WinApplication* app, HANDLE handle) {
    return handle && handle == app->processHeapHandle ? dynamic_cast<ProcessHeap*>(app->getResource(handle)) : nullptr;
}
bool checkFlags(DWORD flags, DWORD allowed, const char* operation) {
    if (!(flags & ~allowed)) return true;
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[modern heap] %s unsupported flags=0x%x", operation, flags);
    return false;
}
x86::reg32 allocate(WinApplication* app, ProcessHeap& heap, DWORD flags, SIZE_T bytes) {
    std::unique_ptr<MemMap> block(MemMap::tryAllocate(std::max<SIZE_T>(bytes, 1)));
    if (!block) {
        if (flags & generateExceptions) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[modern heap] guest heap exhausted; SEH allocation exceptions are unsupported; bytes=%u", bytes);
            NFS2_ASSERT(false);
        }
        return 0;
    }
    auto address = block->getBlockStart();
    if (flags & zeroMemory) std::memset(&app->getMemory<void>(address), 0, bytes);
    heap.allocations.emplace(address, Allocation{std::move(block), bytes});
    return address;
}
}

HANDLE GetProcessHeap(WinApplication* app, x86::CPU& cpu) {
    NFS2_USE(cpu);
    std::lock_guard<std::mutex> lock(heapCreation);
    if (!app->processHeapHandle) app->processHeapHandle = app->allocateResource(new ProcessHeap);
    return app->processHeapHandle;
}
x86::reg32 HeapAlloc(WinApplication* app, x86::CPU& cpu, HANDLE handle, DWORD flags, SIZE_T bytes) {
    NFS2_USE(cpu);
    auto* heap = heapFor(app, handle);
    if (!heap || !checkFlags(flags, noSerialize | generateExceptions | zeroMemory, "HeapAlloc")) return 0;
    std::lock_guard<std::mutex> lock(heap->mutex);
    return allocate(app, *heap, flags, bytes);
}
BOOL HeapFree(WinApplication* app, x86::CPU& cpu, HANDLE handle, DWORD flags, Packed<void> memory) {
    NFS2_USE(cpu);
    auto* heap = heapFor(app, handle);
    if (!heap || !checkFlags(flags, noSerialize, "HeapFree")) return false;
    std::lock_guard<std::mutex> lock(heap->mutex);
    return heap->allocations.erase(x86::reg32(memory)) == 1;
}
SIZE_T HeapSize(WinApplication* app, x86::CPU& cpu, HANDLE handle, DWORD flags, Packed<const void> memory) {
    NFS2_USE(cpu);
    auto* heap = heapFor(app, handle);
    if (!heap || !checkFlags(flags, noSerialize, "HeapSize")) return SIZE_T(-1);
    std::lock_guard<std::mutex> lock(heap->mutex);
    auto found = heap->allocations.find(x86::reg32(memory));
    return found == heap->allocations.end() ? SIZE_T(-1) : found->second.size;
}
x86::reg32 HeapReAlloc(WinApplication* app, x86::CPU& cpu, HANDLE handle, DWORD flags, Packed<void> memory, SIZE_T bytes) {
    NFS2_USE(cpu);
    auto* heap = heapFor(app, handle);
    if (!heap || !checkFlags(flags, noSerialize | generateExceptions | zeroMemory | inPlaceOnly, "HeapReAlloc")) return 0;
    std::lock_guard<std::mutex> lock(heap->mutex);
    auto found = heap->allocations.find(x86::reg32(memory));
    if (found == heap->allocations.end()) return 0;
    auto& old = found->second;
    if (bytes <= old.memory->getBlockSize()) {
        if ((flags & zeroMemory) && bytes > old.size)
            std::memset(&app->getMemory<void>(x86::reg32(memory) + old.size), 0, bytes - old.size);
        old.size = bytes;
        return memory;
    }
    if (flags & inPlaceOnly) return 0;
    auto replacement = allocate(app, *heap, flags, bytes);
    if (!replacement) return 0; // The original allocation remains valid.
    std::memcpy(&app->getMemory<void>(replacement), &app->getMemory<void>(memory), std::min(old.size, bytes));
    heap->allocations.erase(found);
    return replacement;
}
}}
