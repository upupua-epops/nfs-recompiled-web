#pragma once
#include <lib/winapp.h>
#include <SDL3/SDL.h>
#include <array>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <emscripten/emscripten.h>

namespace headless {
inline uint64_t worldUpdates=0,timerCallbacks=0,notifications=0,dispatches=0,integrations=0,controls=0;
inline std::array<unsigned,64> chain{};
inline unsigned depth=0,reports=0;
inline double started=0;
inline std::string quote(const char* s){
    std::string out="\"";for(const unsigned char* p=reinterpret_cast<const unsigned char*>(s);*p;++p){
        if(*p=='"' || *p=='\\'){out+='\\';out+=char(*p);}
        else if(*p<32){char hex[7];std::snprintf(hex,sizeof(hex),"\\u%04x",*p);out+=hex;}
        else out+=char(*p);
    }return out+'"';
}
inline void counters(){
    std::printf("[headless-counters] {\"worldUpdates\":%llu,\"timerCallbacks\":%llu,\"timerNotifications\":%llu,\"callbackDispatchLists\":%llu,\"vehicleControlCalls\":%llu,\"positionIntegrations\":%llu,\"wallMs\":%.3f,\"cadenceClaim\":\"none unless native world execution is reached\"}\n",
        (unsigned long long)worldUpdates,(unsigned long long)timerCallbacks,(unsigned long long)notifications,
        (unsigned long long)dispatches,(unsigned long long)controls,(unsigned long long)integrations,emscripten_get_now()-started);
}
struct Scope {
    unsigned address;win32::WinApplication* app;uint32_t argument;
    Scope(win32::WinApplication* a,x86::CPU& cpu,unsigned pc):address(pc),app(a),argument(cpu.eax){
        if(depth<chain.size())chain[depth]=pc;++depth;
        if(pc==0x48ed30)++timerCallbacks;if(pc==0x42dc60)++notifications;
        if(pc==0x4be3a0)++dispatches;if(pc==0x431430)++controls;
        if(reports++<24)std::printf("[headless-native-entry] pc=0x%x eax=0x%x host=%llu depth=%u\n",pc,argument,(unsigned long long)SDL_GetCurrentThreadID(),depth);
    }
    ~Scope(){
        if(address==0x4c48d0)++worldUpdates;
        if(address==0x4a2c60){
            ++integrations;
            if(integrations<=4 && win32::MemMap::containsRange(argument+0x98,24)){
                std::printf("[headless-vector] guest=0x%x vector98=%g,%g,%g vectorA4=%g,%g,%g interpretation=integrator-fields-not-complete-vehicle-state orientation=unresolved\n",argument,
                    double(app->getMemory<float>(argument+0x98)),double(app->getMemory<float>(argument+0x9c)),double(app->getMemory<float>(argument+0xa0)),
                    double(app->getMemory<float>(argument+0xa4)),double(app->getMemory<float>(argument+0xa8)),double(app->getMemory<float>(argument+0xac)));
            }
        }
        if(depth)--depth;
    }
};
[[noreturn]] inline void unavailable(win32::WinApplication*,x86::CPU& cpu,const char* name){
    std::printf("[headless-blocked] {\"contract\":%s,\"diagnosticIP\":%u,\"esp\":%u,\"observedNativeChain\":[",quote(name).c_str(),unsigned(cpu.ip),unsigned(cpu.esp));
    for(unsigned i=0;i<std::min<unsigned>(depth,chain.size());++i){if(i)std::putchar(',');std::printf("%u",chain[i]);}
    std::puts("],\"result\":\"unimplemented external contract; no return value, window, capability or device fabricated\"}");
    counters();
    const int flags=EM_LOG_C_STACK|EM_LOG_JS_STACK;
    char trace[4096]{};emscripten_get_callstack(flags,trace,sizeof(trace));
    std::fprintf(stderr,"[headless-stack] %s\n",trace);std::fflush(nullptr);
    // Deliberate process boundary. No claim of normal game shutdown or resource
    // retirement; the runner records this as BLOCKED, never successful physics.
    std::exit(78);
}
}
