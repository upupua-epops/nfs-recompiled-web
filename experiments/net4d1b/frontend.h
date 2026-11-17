#pragma once
// Harness only. All derived state is written by whole original native routines.
namespace net4d1b {
inline uint32_t readyButton=0;
template<class Invoke> void prepare(win32::WinApplication* app,x86::CPU& cpu,Invoke invoke){
 using U=uint32_t;
 invoke(0x4a6e10);invoke(0x4a6e68);invoke(0x4a6ec4);
 invoke(0x43bcf0);const U loaderEax=invoke(0x439d90);
 const U count=invoke(0x438bd0),metadata=invoke(0x439a50,app->getMemory<U>(0x6fd2bc));
 assert(count>0&&count<=50&&metadata!=0);
 invoke(0x4d1750,app->getMemory<U>(0x6fbb4c));
 assert(U(app->getMemory<U>(0x563a80))!=0);
 assert(invoke(0x449510,0x537944,1)==1);
 readyButton=invoke(0x442a40,0x6040d0,0x53a9cc);
 assert(readyButton&&win32::MemMap::containsRange(readyButton,0xbc));
 assert((uint8_t(app->getMemory<uint8_t>(readyButton+4))&1)==0);
 assert(U(app->getMemory<U>(readyButton+0x58))==0&&U(app->getMemory<U>(readyButton+0x64))==0);
 std::printf("NET4D1B-BOOTSTRAP {\"catalogCount\":%u,\"selectedMetadata\":%u,\"catalogLoaderEax\":%u,\"readyButton\":%u,\"threadData\":%u,\"vmHeld\":%s}\n",count,metadata,loaderEax,readyButton,U(app->getMemory<U>(0x9f642c)),app->executionContextHeld(cpu)?"true":"false");std::fflush(stdout);
}
}
