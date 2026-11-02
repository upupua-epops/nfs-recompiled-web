#include "../experiments/modern-glide3/native_visibility_audit.h"
#include <cassert>
#include <cstring>
#include <map>
#include <iostream>
struct CPU {uint32_t eax=0,edi=0,ebp=0x8000;struct {bool zf=false;} flags;};
int main(){
    driver_glide3::NativeVisibilityAudit audit;
    std::map<uint32_t,uint32_t> memory;CPU cpu;
    auto put=[&](uint32_t a,uint32_t x){memory[a]=x;};
    auto pf=[&](uint32_t a,float x){uint32_t b;std::memcpy(&b,&x,4);put(a,b);};
    auto u=[&](uint32_t a){return memory.at(a);};
    auto f=[&](uint32_t a){const auto b=u(a);float x;std::memcpy(&x,&b,4);return x;};
    auto observe=[&](unsigned pc){auto before=cpu;const auto image=memory;audit.observe(pc,cpu,u,f);assert(memory==image && !std::memcmp(&before,&cpu,sizeof(cpu)));};
    put(0x5dd830,0x5dd0e0);put(0x5dd0e0+0x10,89);put(0x5dd83c,119);
    put(0x6fbc28,2);put(0x6fd1e4,1280);put(0x6fd1e8,720);put(0x7d3684,1000);
    pf(0x5dd0e0+0x34,275);pf(0x5dd0e0+0x40,61);pf(0x5dd0e0+0x44,83);
    put(cpu.ebp-0x24,0x400100);put(0x400100,0xffff0001);pf(cpu.ebp-0x20,10000);
    observe(0x41cdc0);cpu.edi=87;cpu.eax=0;observe(0x41ceb5);observe(0x41cf47);
    put(0x5dd0e0+0x10,90);put(0x7d3684,1001);observe(0x41cdc0);cpu.eax=1;observe(0x41ceb5);observe(0x41cf47);
    cpu.eax=2;observe(0x41ceb5);cpu.flags.zf=true;observe(0x41cf47);cpu.flags.zf=false;
    std::cout<<"VISIBILITY-MEDIUM:"<<audit.json()<<'\n';
    std::cout<<"VISIBILITY-EMPTY-WINDOW:"<<audit.json()<<'\n';
    put(0x6fbc28,0);pf(0x5dd0e0+0x34,500);pf(0x5dd0e0+0x40,500);pf(0x5dd0e0+0x44,500);
    observe(0x41cdc0);cpu.eax=2;put(0x400100,1);observe(0x41ceb5);observe(0x41cf47);
    std::cout<<"VISIBILITY-FULL:"<<audit.json()<<'\n';
    put(0x5dd830,0x5dd134);put(0x5dd134+0x10,90);
    pf(0x5dd134+0x34,200);pf(0x5dd134+0x40,44);pf(0x5dd134+0x44,60);
    observe(0x41cdc0);cpu.edi=88;cpu.eax=0;observe(0x41ceb5);observe(0x41cf47);
    std::cout<<"VISIBILITY-SEPARATE-VIEWS:"<<audit.json()<<'\n';
    put(0x5dd830,0x5dd0e0);observe(0x41cdc0);cpu.edi=87;
    for(unsigned i=0;i<1000;++i){put(0x7d3684,1002+i);cpu.eax=i%3;observe(0x41ceb5);observe(0x41cf47);}
    cpu.edi=512;observe(0x41ceb5);observe(0x41cf47);
    put(0x5dd830,0xdeaddead);observe(0x41cdc0);
    const auto text=audit.json();assert(text.size()<6000);std::cout<<"VISIBILITY-BOUNDED:"<<text<<'\n';
    audit={};std::cout<<"VISIBILITY-NEW-CONFIGURATION:"<<audit.json()<<'\n';
    std::puts("NATIVE-VISIBILITY-AUDIT-PASS: readonly CPU/memory, native LOD vs reservation, config/epoch/window split, 32 events, unknown view/bounds; no game/GL");
}
