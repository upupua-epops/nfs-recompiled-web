#pragma once
#include <lib/diagnosticsnapshot.h>
#include <array>
#include <atomic>
namespace driver_glide3 {
// Serialized guest writer, browser-only reader. Bounded, allocation-free read;
// a busy/changing publication never replaces the last coherent browser copy.
template<size_t Capacity> class RaceSnapshot {
    win32::DiagnosticSnapshot<Capacity> shared;
    std::array<std::array<char,Capacity>,2> copy{};
    unsigned active=0;bool haveCopy=false;
    std::atomic<unsigned> failures{0};std::atomic<bool> rejected{false};
    unsigned status=1; // Ready0, Empty1, Busy2, publication rejected3.
public:
    template<class Gate> bool publish(const char* text,size_t size,Gate gate){
        if(shared.publish(text,size,gate)){rejected.store(false,std::memory_order_release);return true;}
        failures.fetch_add(1,std::memory_order_relaxed);rejected.store(true,std::memory_order_release);return false;
    }
    bool publish(const char* text,size_t size){return publish(text,size,[]{});}
    const char* read(){
        using Result=typename win32::DiagnosticSnapshot<Capacity>::Result;
        const unsigned candidate=active^1;
        const auto result=shared.read(copy[candidate].data(),Capacity);
        status=result==Result::Ready?0:result==Result::Empty?1:2;
        if(result==Result::Ready){active=candidate;haveCopy=true;}
        return haveCopy?copy[active].data():"{\"status\":\"observer pending publication\"}";
    }
    unsigned readStatus() const{return rejected.load(std::memory_order_acquire)?3:status;}
    unsigned publicationFailures() const{return failures.load(std::memory_order_relaxed);}
};
}
