#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <thread>
#include "../experiments/net4e12p/state.h"
int main(){using namespace net4e12p;
 assert(!win32::nativewaitaudit::csHook.load()&&!win32::nativewaitaudit::mutexHook.load()&&!win32::nativewaitaudit::vmHook.load());
 Cell cell;std::array<Q,20> row{};assert(!cell.read(row));unsigned coherent=0;std::atomic<bool> done{false};
 std::thread writer([&]{for(Q i=1;i<=20000;++i){std::array<Q,20> r{};for(auto& x:r)x=i;cell.put(r);}done=true;});
 while(!done.load()){if(cell.read(row)){++coherent;for(auto x:row)assert(x==row[0]);}}writer.join();assert(cell.read(row)&&row[0]==20000);
 const auto before=sequence.load();win32::nativewaitaudit::key(10,256,27);assert(sequence==before&&!armed);
 {Installation install(nullptr);
  onKey(10,256,13);assert(!armed);onKey(10,256,27);assert(armed&&win32::nativewaitaudit::vmHook.load());
  std::thread another([]{onKey(10,257,27);});another.join();
  const int t=threadSlot();assert(t>=0&&threads[t].firstKey[0].read(row)&&row[4]==256&&row[5]==27);
  // Scalar diagnostic records only: no guest participant/ACK/packet is written.
  auto* opaque=reinterpret_cast<win32::Mutex*>(uintptr_t(0x1234));objects[0].identity=0x1234;objects[0].generation=1;
  onMutex(opaque,false,17,0x4f7fa0,1,0);assert(objects[0].state.read(row)&&row[3]==17&&row[5]==1);
  onMutex(opaque,false,17,0x4f7fa0,2,0);assert(objects[0].state.read(row)&&row[5]==2);
  const auto n=vm.state.count.load();onMutex(opaque,true,17,0x4f7fa0,1,0);assert(vm.state.count==n);
  csOutstanding=1;onMutex(opaque,true,17,0x4f7fa0,1,2);assert(vm.state.read(row)&&row[3]==17&&row[5]==1&&row[6]==2);
  onMutex(opaque,false,0,0x4f7fa0,0,0);assert(objects[0].state.read(row)&&row[3]==0&&row[5]==0);
  assert(!snapshot().empty());
 }
 assert(!enabled&&!win32::nativewaitaudit::csHook.load()&&!win32::nativewaitaudit::mutexHook.load()&&!win32::nativewaitaudit::vmHook.load()&&!win32::nativewaitaudit::keyHook.load());
 std::printf("NET4E12P-DIAGNOSTICS PASS; 20000 concurrent publications; coherent reads=%u; no guest/native/protocol state created\n",coherent);
}
