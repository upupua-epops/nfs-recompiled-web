#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <lib/mutex.h>
#include "../experiments/net4e12p/state.h"
// Original uncontended Mutex work only; no game/VM/EA/world model.
int main(){using namespace net4e12p;win32::Mutex mutex("passive audit overhead fixture");
 Installation install(nullptr);objects[0].identity=reinterpret_cast<uintptr_t>(&mutex);objects[0].generation=1;
 for(unsigned round=0;round<8;++round){const bool recording=round&1;win32::nativewaitaudit::mutexHook=recording?onMutex:nullptr;
  const double begin=win32::webperf::now();for(unsigned i=0;i<20000;++i){mutex.lock();mutex.unlock();}const double elapsed=win32::webperf::now()-begin;
  std::printf("NET4E12P-OVERHEAD {\"round\":%u,\"recording\":%s,\"operations\":20000,\"ms\":%.9g}\n",round,recording?"true":"false",elapsed);
 }
 std::printf("NET4E12P-OVERHEAD-SUMMARY {\"acquisitionsObserved\":%llu,\"releasesObserved\":%llu}\n",(unsigned long long)objects[0].acquires.load(),(unsigned long long)objects[0].releases.load());
}
