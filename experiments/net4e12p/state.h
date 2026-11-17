#pragma once
// Bounded passive atomic witnesses. No logger mutex, VM/CS operation or retry.
#include <lib/nativewaitaudit.h>
#include <lib/pauseaudit.h>
#include <lib/webperformance.h>
#include <array>
#include <sstream>
#include <SDL3/SDL.h>
namespace net4e12p {
using U=uint32_t;using Q=uint64_t;
static_assert(std::atomic<Q>::is_always_lock_free,"Passive witnesses require lock-free 64-bit atomics");
inline std::atomic<bool> enabled{false},armed{false};
inline std::atomic<win32::WinApplication*> application{nullptr};
inline std::atomic<Q> sequence{0},overflow{0};
inline std::atomic<U> csOutstanding{0};
inline std::atomic<U> machine{~0u},machines{0},hostRole{~0u},epoch{0};
inline Q now(){return Q(win32::webperf::now()*1000.);}
// Each cell has one writer, or writers serialized by an ORIGINAL object lock.
// One attempt only: readers report inconsistent rather than spinning or waiting.
struct Cell {
 std::atomic<Q> version{0},count{0};std::array<std::atomic<Q>,20> values{};
 void put(const std::array<Q,20>& row){version.fetch_add(1,std::memory_order_acq_rel);for(U j=0;j<20;++j)values[j].store(row[j],std::memory_order_relaxed);++count;version.fetch_add(1,std::memory_order_release);}
 bool read(std::array<Q,20>& row)const{const Q a=version.load(std::memory_order_acquire);if(!a||(a&1))return false;for(U j=0;j<20;++j)row[j]=values[j].load(std::memory_order_relaxed);std::atomic_thread_fence(std::memory_order_acquire);return version.load(std::memory_order_relaxed)==a;}
};
struct Thread {std::atomic<Q> host{0};std::array<Cell,10> lanes;std::array<Cell,6> firstKey,lastKey;};
inline std::array<Thread,12> threads;
inline thread_local int slot=-1;
inline thread_local U csIndex=0,csPC=0;
class CsSite {U previous;public:explicit CsSite(U pc):previous(csPC){csPC=pc;}~CsSite(){csPC=previous;}};
inline thread_local Q csObject=0;
inline thread_local bool csWaiting=false;
inline int threadSlot(){const Q h=Q(SDL_GetCurrentThreadID())+1;if(!h){++overflow;return -1;}if(slot>=0)return slot;for(U j=0;j<threads.size();++j){Q empty=0;if(threads[j].host.load()==h||threads[j].host.compare_exchange_strong(empty,h)){slot=int(j);return slot;}}++overflow;return -1;}
inline void record(U lane,U pc,U stage,Q object=0,Q a=0,Q b=0,Q c=0,Q d=0,Q e=0,Q f=0,Q g=0,Q h=0,Q i=0){
 if(!enabled.load(std::memory_order_relaxed)||lane>=10)return;const int t=threadSlot();if(t<0)return;
 threads[t].lanes[lane].put({++sequence,now(),win32::pauseaudit::entry(),pc,stage,object,a,b,c,d,e,f,g,h,i,0,0,0,0,0});
}
struct Object {std::atomic<Q> identity{0},generation{0},since{0},lastHold{0},acquires{0},releases{0},storageAddress{0};std::array<std::atomic<Q>,11> stages{};std::atomic<bool> coverage{false};Cell state;};
inline std::array<Object,2> objects;inline Object vm;
inline Cell firstTrigger;inline std::atomic<bool> triggerClaimed{false};
inline void onMutex(win32::Mutex* ptr,bool isVm,Q owner,U entry,U depth,U waiting){
 if(isVm&&!csOutstanding.load(std::memory_order_relaxed)&&!waiting){if(vm.coverage.load(std::memory_order_relaxed)){vm.coverage=false;vm.since=0;vm.lastHold=0;}return;}
 Object* object=nullptr;const Q id=reinterpret_cast<uintptr_t>(ptr);
 if(isVm)object=&vm;else for(auto& x:objects)if(x.identity.load(std::memory_order_acquire)==id){object=&x;break;}
 if(!object)return;
 // Called while the ORIGINAL object/VM metadata mutex is already held.
 const Q at=now();std::array<Q,20> prior{};const bool valid=object->state.read(prior);const Q previous=valid&&prior[2]==object->generation.load()?prior[3]:0;
 if(owner&&(previous!=owner||!object->coverage.load())){object->since=at;++object->acquires;}
 if(!owner&&previous){const Q since=object->since.load();object->lastHold=since&&at>=since?at-since:0;++object->releases;object->since=0;}
 object->coverage=true;
 if(isVm&&object->identity.load()!=id){object->identity=id;++object->generation;}
 object->state.put({++sequence,at,object->generation.load(),owner,entry,depth,waiting,object->since.load(),object->lastHold.load(),0,0,0,0,0,0,0,0,0,0,0});
}
inline void arm(){if(!armed.exchange(true))win32::nativewaitaudit::vmHook.store(onMutex,std::memory_order_release);}
inline void onKey(U stage,U message,U key){
 if(key!=27||(message!=256&&message!=257)||stage<10||stage>15)return;arm();const U k=stage-10;const int t=threadSlot();if(t<0)return;auto& firstKey=threads[t].firstKey;auto& lastKey=threads[t].lastKey;
 // A browser key and guest key have distinct stages; each stage's first
 // publication has one actual producer thread in this runtime contract.
 const std::array<Q,20> row{++sequence,now(),win32::pauseaudit::entry(),stage,message,key,SDL_GetCurrentThreadID(),0,0,0,0,0,0,0,0,0,0,0,0,0};
 if(!firstKey[k].version.load())firstKey[k].put(row);lastKey[k].put(row);
}
inline void onCs(win32::WinApplication* a,const x86::CPU& c,U stage,win32::Mutex** storage,win32::Mutex* ptr){
 if(a!=application.load(std::memory_order_acquire))return;
 if(stage==8){for(U j=0;j<2;++j){auto& o=objects[j];if(o.identity.load()==reinterpret_cast<uintptr_t>(ptr)){++o.stages[8];record(5,csPC,8,reinterpret_cast<uintptr_t>(ptr),j+1);o.identity=0;++o.generation;}}return;}
 if(stage==1||stage==6){csIndex=0;csObject=0;
  // Original Enter/Leave/Delete ABI owns VM here. Slots are in the pinned
  // original image; compare storage identity without probing/locking a map.
  for(U j=0;j<2;++j){const U address=a->getMemory<U>(j?0x564480:0x7d36d8);
   if(address&&storage==&a->getMemory<win32::Mutex*>(address)){csIndex=j+1;csObject=reinterpret_cast<uintptr_t>(ptr);auto& o=objects[j];
    if(stage==8){record(5,csPC,stage,csObject,csIndex);o.identity=0;++o.generation;return;}
    if(o.identity.load()!=csObject){o.identity=csObject;++o.generation;o.since=0;o.lastHold=0;}o.storageAddress=address;break;
   }
  }
 }
 if(!csIndex)return;if(stage<11)++objects[csIndex-1].stages[stage];
 if(!armed.load(std::memory_order_relaxed))return;
 if(stage==1){csWaiting=true;++csOutstanding;}
 record(5,csPC,stage,csObject,csIndex,U(c.efs));
 if(stage==5&&csWaiting){csWaiting=false;--csOutstanding;}
}
class Installation {
public:
 explicit Installation(win32::WinApplication* a){application=a;enabled=true;win32::nativewaitaudit::csHook=onCs;win32::nativewaitaudit::mutexHook=onMutex;win32::nativewaitaudit::keyHook=onKey;}
 ~Installation(){win32::nativewaitaudit::csHook=nullptr;win32::nativewaitaudit::mutexHook=nullptr;win32::nativewaitaudit::vmHook=nullptr;win32::nativewaitaudit::keyHook=nullptr;win32::nativewaitaudit::cpuHook=nullptr;enabled=false;application=nullptr;}
 Installation(const Installation&)=delete;Installation& operator=(const Installation&)=delete;
};
inline void cellJson(std::ostream& o,const Cell& cell){std::array<Q,20> row{};const bool coherent=cell.read(row);o<<"{\"coherent\":"<<(coherent?"true":"false")<<",\"writes\":"<<cell.count<<",\"data\":[";if(coherent)for(U j=0;j<20;++j){if(j)o<<',';o<<row[j];}o<<"]}";}
inline std::string snapshot(){std::ostringstream o;o<<"{\"schema\":1,\"passiveOnly\":true,\"enabled\":"<<enabled<<",\"armed\":"<<armed<<",\"nowUs\":"<<now()<<",\"machine\":"<<machine<<",\"machines\":"<<machines<<",\"hostRole\":"<<hostRole<<",\"epoch\":"<<epoch<<",\"sequence\":"<<sequence<<",\"csOutstanding\":"<<csOutstanding<<",\"slotOverflow\":"<<overflow<<",\"cellFields\":\"sequence,monotonicUs,guestEntry,pc,stage,object,a,b,c,d,e,f,g,h,i,reserved5\",\"nativeSampleFields\":\"sequence,monotonicUs,guestEntry,pc,stage,zero,nativeClock79c1a4,raceTicks7d3684,pause7d36a0,inputDisabled560108,pending7d36c0,target7d36c8,published7d36cc,consumed7d5714,produced7d5718,cancel7a22dc,request7a229c,go7d3680,machines,machine\",\"objectFields\":\"sequence,monotonicUs,observerGeneration,ownerHost,ownerEntry,depth,waiting,holdStartUs,lastHoldUs,reserved11\",\"lanes\":\"world,sendSite,sendEntry,providerSend,callback,criticalSection,barrier,receive,nativeSample,priorObserver\",\"csStages\":\"1 before VM release;2 before original CS lock;3 original lock returned;4 before VM readmission;5 VM readmitted;6 release intent;7 original unlock returned;8 native delete;9 Leave before VM readmission;10 Leave VM readmitted\",\"vmCoverage\":\"existing metadata transitions while a monitored CS acquire is outstanding OR VM has contenders; otherwise cache may be stale. VM hold intervals start at first observation after a coverage gap\",\"keyFields\":\"sequence,monotonicUs,guestEntry,stage,message,key,hostThread,reserved13\",\"ownershipSemantics\":\"mirrors observed under original locks before their SDL unlock; coherent single cells only, no global atomic snapshot; zero can precede actual SDL unlock briefly; generations are observer generations\",\"objects\":[";
 for(U j=0;j<3;++j){if(j)o<<',';const auto& x=j==2?vm:objects[j];o<<"{\"nativeSlot\":"<<(j==0?0x7d36d8:j==1?0x564480:0)<<",\"identity\":"<<x.identity<<",\"generation\":"<<x.generation<<",\"acquisitionsObserved\":"<<x.acquires<<",\"releasesObserved\":"<<x.releases<<",\"coverageActiveApprox\":"<<x.coverage<<",\"storageGuestAddress\":"<<x.storageAddress<<",\"csStagesCount\":[";for(U k=0;k<11;++k){if(k)o<<',';o<<x.stages[k];}o<<"],\"state\":";cellJson(o,x.state);o<<'}';}
 o<<"],\"firstTrigger\":";cellJson(o,firstTrigger);o<<",\"threads\":[";bool comma=false;for(const auto& t:threads){if(!t.host.load())continue;if(comma)o<<',';comma=true;o<<"{\"host\":"<<(t.host.load()-1)<<",\"lanes\":[";for(U j=0;j<10;++j){if(j)o<<',';cellJson(o,t.lanes[j]);}o<<"],\"keys\":[";for(U j=0;j<6;++j){if(j)o<<',';o<<"{\"stage\":"<<j+10<<",\"first\":";cellJson(o,t.firstKey[j]);o<<",\"last\":";cellJson(o,t.lastKey[j]);o<<'}';}o<<"]}";}o<<"]}";return o.str();}
}
