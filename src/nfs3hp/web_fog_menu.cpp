#include "web_fog_menu.h"
#include <lib/webfog.h>
#include <array>
#include <cstring>
#ifdef __EMSCRIPTEN__
#include <emscripten/threading.h>
#endif
extern "C" int nfs_web_set_fog_level(unsigned);
namespace nfs3hp {
namespace {
constexpr unsigned Binding=0x556924,Boolean=0x6fd1d4,FirstTextId=1955;
class FogMenu:public win32::GenericResource {
public:
    auto word(unsigned p) {return app.getMemory<x86::reg32>(p);}
    FogMenu(win32::WinApplication& owner):app(owner),memory(16) {
        oldLabels=word(Binding+4);oldVariable=word(Binding+16);
        NFS2_ASSERT(oldLabels==0x5561be && oldVariable==Boolean);
        word(base())=unsigned(win32::webFogLevel());
        for(unsigned i=0;i<6;++i)app.getMemory<x86::reg16>(base()+4+i*2)=i<5 ? FirstTextId+i : 0;
        word(Binding+4)=base()+4;word(Binding+16)=base();sync();
    }
    ~FogMenu() {word(Binding+4)=oldLabels;word(Binding+16)=oldVariable;app.fogMenuHandle=0;}
    unsigned base() const {return memory.getBlockStart();}
    void sync() {word(Boolean)=win32::webFogLevel()!=win32::FogLevel::Off ? 1 : 0;}
    void open(unsigned menu) {
        NFS2_ASSERT(depth<frames.size());
        if(!depth) {word(base())=unsigned(win32::webFogLevel());sync();}
        frames[depth++]={menu,word(base()),false};
        SDL_Log("[fog menu] open scope=%u depth=%u confirmed=%s draft=%u",menu,depth,win32::fogLevelName(win32::webFogLevel()),unsigned(word(base())));
    }
    void cancel(unsigned menu) {NFS2_ASSERT(depth && frames[depth-1].menu==menu);frames[depth-1].cancel=true;}
    bool finish(unsigned menu,const x86::CPU& cpu) {
        NFS2_ASSERT(depth && frames[depth-1].menu==menu);
        const auto frame=frames[--depth];
        if(frame.cancel)word(base())=frame.before;
        const unsigned value=word(base());NFS2_ASSERT(win32::validFogLevel(value));
        bool done=!frame.cancel && !depth;
        if(done) {
#ifdef __EMSCRIPTEN__
            const int accepted=MAIN_THREAD_EM_ASM_INT({return Module['nfsFogState']?.commit($0) ? 1 : 0;},value);
            NFS2_ASSERT(accepted==1 && unsigned(win32::webFogLevel())==value);
#else
            NFS2_ASSERT(nfs_web_set_fog_level(value)==1);
#endif
        }
        sync();
        if(!depth) {
            // Recompute the original capability AND game/pass eligibility cache.
            // Borrow a native call frame, preserving the interrupted menu CPU.
            NFS2_ASSERT(cpu.esp>=4 && win32::MemMap::containsRange(cpu.esp-4,4));
            auto copy=cpu;copy.esp-=4;app.dynamic_call(0x431c1c,copy);
            NFS2_ASSERT(!copy.terminate && copy.esp==cpu.esp);
        }
        SDL_Log("[fog menu] %s scope=%u depth=%u draft=%u confirmed=%s boolean=%u; %s",frame.cancel?"cancel":"Done",menu,depth,value,
            win32::fogLevelName(win32::webFogLevel()),unsigned(word(Boolean)),done?"storage transaction requested; not yet saved":"no preference save");
        return done;
    }
private:
    struct Frame {unsigned menu,before;bool cancel;};
    win32::WinApplication& app;win32::MemMap memory;unsigned oldLabels,oldVariable,depth=0;
    std::array<Frame,3> frames{};
};
FogMenu& state(win32::WinApplication& app) {
    auto* result=dynamic_cast<FogMenu*>(app.getResource(app.fogMenuHandle));NFS2_ASSERT(result);return *result;
}
}
void installWebFogMenu(win32::WinApplication& app) {
    NFS2_ASSERT(!app.fogMenuHandle);app.fogMenuHandle=app.allocateResource(new FogMenu(app));
}
bool resolveWebFogText(win32::WinApplication& app,x86::CPU& cpu) {
    const unsigned id=cpu.eax;
    if(id<FirstTextId || id>=FirstTextId+5)return false;
    // Only new IDs bypass the native 1954 cap / embedded fallback table.
    const unsigned text=app.getMemory<x86::reg32>(0x563a80);
    NFS2_ASSERT(win32::MemMap::containsRange(text,(FirstTextId+5)*4));
    NFS2_ASSERT(app.getMemory<x86::reg32>(text)==(FirstTextId+5)*4);
    const unsigned offset=app.getMemory<x86::reg32>(text+id*4);
    NFS2_ASSERT(offset>=(FirstTextId+5)*4 && offset<=UINT32_MAX-text);
    const char* label=win32::fogLevelName(win32::FogLevel(id-FirstTextId));
    const size_t length=std::strlen(label)+1;
    NFS2_ASSERT(win32::MemMap::containsRange(text+offset,length));
    NFS2_ASSERT(!std::memcmp(&app.getMemory<char>(text+offset),label,length));
    NFS2_ASSERT(cpu.esp<=UINT32_MAX-4);
    cpu.eax=text+offset;cpu.esp+=4;return true;
}
bool fogMenuEvent(win32::WinApplication& app,const x86::CPU& cpu,unsigned pc) {
    NFS2_USE(cpu);auto& s=state(app);
    switch(pc) {
    case 0x448440:s.open(0);break;
    case 0x448610:s.open(1);break;
    case 0x44d2a0:s.open(2);break;
    case 0x4484e8:s.cancel(0);break;
    case 0x4487b1:s.cancel(1);break;
    case 0x44d466:s.cancel(2);break;
    case 0x44854f:return s.finish(0,cpu);
    case 0x4487c8:return s.finish(1,cpu);
    case 0x44d4b7:return s.finish(2,cpu);
    case 0x431c21:s.sync();break; // Before original capability/pass gates, not a new fogged pass.
    default:NFS2_ASSERT(false);
    }
    return false;
}
}
