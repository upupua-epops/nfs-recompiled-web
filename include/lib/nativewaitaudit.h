#ifndef LIB_NATIVEWAITAUDIT_H
#define LIB_NATIVEWAITAUDIT_H
// Optional passive witnesses. Null by default; never participate in admission.
#include <atomic>
#include <cstdint>
#include <lib/winapp.h>
namespace win32 {class Mutex;namespace nativewaitaudit {
using CsHook=void(*)(WinApplication*,const x86::CPU&,unsigned,Mutex**,Mutex*);
using MutexHook=void(*)(Mutex*,bool,uint64_t,uint32_t,unsigned,unsigned);
using CpuHook=void(*)(WinApplication*,const x86::CPU&,uint32_t);
using KeyHook=void(*)(unsigned,unsigned,unsigned);
static_assert(std::atomic<CsHook>::is_always_lock_free&&std::atomic<MutexHook>::is_always_lock_free&&std::atomic<KeyHook>::is_always_lock_free&&std::atomic<CpuHook>::is_always_lock_free,"Passive hooks require lock-free pointers");
inline std::atomic<CsHook> csHook{nullptr};
inline std::atomic<MutexHook> mutexHook{nullptr},vmHook{nullptr};
inline std::atomic<KeyHook> keyHook{nullptr};
inline std::atomic<CpuHook> cpuHook{nullptr};
inline void cs(WinApplication* a,const x86::CPU& c,unsigned stage,Mutex** storage,Mutex* object){if(auto f=csHook.load(std::memory_order_relaxed))f(a,c,stage,storage,object);}
inline void mutex(Mutex* object,bool vm,uint64_t owner,uint32_t entry,unsigned depth,unsigned waiting){if(auto f=(vm?vmHook:mutexHook).load(std::memory_order_relaxed))f(object,vm,owner,entry,depth,waiting);}
inline void cpu(WinApplication* a,const x86::CPU& c,uint32_t entry){if(auto f=cpuHook.load(std::memory_order_relaxed))f(a,c,entry);}
inline void key(unsigned stage,unsigned message,unsigned value){if(auto f=keyHook.load(std::memory_order_relaxed))f(stage,message,value);}
}}
#endif
