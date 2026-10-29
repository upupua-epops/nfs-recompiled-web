#ifndef LIB_DIAGNOSTICSNAPSHOT_H
#define LIB_DIAGNOSTICSNAPSHOT_H
#include <array>
#include <atomic>
#include <cstddef>
#include <cstring>

namespace win32 {
// Single writer, concurrent readers. Every byte is atomic (a seqlock alone
// would not make concurrent non-atomic C++ accesses valid). Readers never wait.
template<size_t Capacity> class DiagnosticSnapshot {
public:
    static_assert(std::atomic<unsigned char>::is_always_lock_free &&
                  std::atomic<unsigned>::is_always_lock_free &&
                  std::atomic<size_t>::is_always_lock_free,"Diagnostic readers must not acquire hidden locks");
    enum class Result {Ready,Empty,Busy,TooSmall};
    template<class Gate> bool publish(const char* data,size_t size,Gate gate) {
        if(size>=Capacity) return false;
        version.fetch_add(1,std::memory_order_acq_rel);gate();
        // Reading any byte from a newer publication must also make its odd
        // version happen-before the reader's final version check.
        for(size_t i=0;i<size;++i) bytes[i].store(static_cast<unsigned char>(data[i]),std::memory_order_release);
        length.store(size,std::memory_order_release);
        version.fetch_add(1,std::memory_order_release);return true;
    }
    bool publish(const char* data,size_t size) {return publish(data,size,[]{});}
    Result read(char* output,size_t capacity) const {
        const auto before=version.load(std::memory_order_acquire);
        if(before&1) return Result::Busy;
        const size_t size=length.load(std::memory_order_acquire);
        if(!before) return Result::Empty;
        if(size>=capacity) return Result::TooSmall;
        for(size_t i=0;i<size;++i) output[i]=char(bytes[i].load(std::memory_order_acquire));
        if(version.load(std::memory_order_acquire)!=before) return Result::Busy;
        output[size]=0;return Result::Ready;
    }
private:
    std::array<std::atomic<unsigned char>,Capacity> bytes{};
    std::atomic<unsigned> version{0};
    std::atomic<size_t> length{0};
};
}
#endif
