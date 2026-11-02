#pragma once
#include <array>
#include <map>
#include <mutex>
#include <cstdint>

// Real, experiment-only Win9x TLS subset: 64 process slots, opaque guest values
// scoped to a registered guest thread context. No host pointer conversion.
// Context registration/retirement is explicit so reused FS addresses start empty.
class DriverTLS {
    std::mutex mutex;
    std::array<bool,64> used{};
    std::map<uint32_t,std::array<uint32_t,64>> threads;
public:
    std::size_t contextCount() {std::lock_guard<std::mutex> lock(mutex);return threads.size();}
    void start(uint32_t thread) {std::lock_guard<std::mutex> lock(mutex);threads[thread]={};}
    void finish(uint32_t thread) {std::lock_guard<std::mutex> lock(mutex);threads.erase(thread);}
    uint32_t allocate() {
        std::lock_guard<std::mutex> lock(mutex);
        for(unsigned i=0;i<used.size();++i) if(!used[i]) {used[i]=true;return i;}
        return 0xffffffff;
    }
    bool release(uint32_t index) {
        std::lock_guard<std::mutex> lock(mutex);
        if(index>=used.size() || !used[index]) return false;
        used[index]=false;for(auto& thread:threads) thread.second[index]=0;return true;
    }
    bool get(uint32_t thread,uint32_t index,uint32_t& value) {
        std::lock_guard<std::mutex> lock(mutex);
        auto found=threads.find(thread);
        if(index>=used.size() || !used[index] || found==threads.end()) return false;
        value=found->second[index];return true;
    }
    bool set(uint32_t thread,uint32_t index,uint32_t value) {
        std::lock_guard<std::mutex> lock(mutex);
        auto found=threads.find(thread);
        if(index>=used.size() || !used[index] || found==threads.end()) return false;
        found->second[index]=value;return true;
    }
};
