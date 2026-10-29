#include <web_fog_menu.h>
#include <lib/webfog.h>
#include <SDL3/SDL.h>
#include <emscripten.h>
#include <emscripten/threading.h>
#include <cstdio>
#include <cstring>
#include <native_fog_navigation.h>
extern "C" int nfs_web_set_fog_level(unsigned);
class App:public win32::WinApplication {
public:App():WinApplication("fog-menu-probe",0x400000,{{nullptr,0x400000,0x800000}}){}
};
int main() {
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    MAIN_THREAD_EM_ASM({Module.fogMenuCommits=[];Module.nfsFogState={commit(index){Module.fogMenuCommits.push(index);return Module._nfs_web_set_fog_level(index)===1;}};});
    {
        App app;auto u=[&](unsigned p){return app.getMemory<x86::reg32>(p);};
        u(0x556928)=0x5561be;u(0x556934)=0x6fd1d4;
        app.registerMethod(0x431c1c,{"native fog gate fixture",&fog_navigation::gate});
        nfs3hp::installWebFogMenu(app);const unsigned draft=u(0x556934),labels=u(0x556928);
        NFS2_ASSERT(draft!=0x6fd1d4 && labels!=0x5561be);
        win32::MemMap stack(4096);const unsigned widget=0x400100;
        x86::CPU nav{};nav.ecx=labels;fog_navigation::count(&app,nav);NFS2_ASSERT(nav.eax==5);
        nav.ebp=stack.getBlockStart()+1024;u(nav.ebp-0x10)=draft;u(nav.ebp-8)=labels;nav.ebx=widget;
        u(draft)=0;
        for(unsigned step=0;step<10;++step) {nav.eax=5;fog_navigation::right(&app,nav);NFS2_ASSERT(u(draft)==(step+1)%5);}
        for(unsigned step=0;step<10;++step) {nav.eax=5;fog_navigation::left(&app,nav);NFS2_ASSERT(u(draft)==(14-step)%5);}
        // Actual translated edit branches; native redraw/sound are outside this fixture.
        x86::CPU cpu{};cpu.esp=stack.getBlockStart()+2048;
        win32::MemMap text(8192);u(0x563a80)=text.getBlockStart();u(text.getBlockStart())=1960*4;
        unsigned cursor=1960*4;
        for(unsigned index=0;index<5;++index) {
            const char* name=win32::fogLevelName(win32::FogLevel(index));
            const auto length=std::strlen(name)+1;u(text.getBlockStart()+(1955+index)*4)=cursor;
            std::memcpy(&app.getMemory<char>(text.getBlockStart()+cursor),name,length);cursor+=length;
        }
        for(unsigned fallback:{0u,1u})for(unsigned index=0;index<5;++index) {
            u(0x7a1b94)=fallback;auto lookup=cpu;lookup.eax=1955+index;auto expected=lookup;
            expected.eax=text.getBlockStart()+unsigned(u(text.getBlockStart()+(1955+index)*4));expected.esp+=4;
            NFS2_ASSERT(nfs3hp::resolveWebFogText(app,lookup) && !std::memcmp(&lookup,&expected,sizeof(lookup)));
        }
        auto untouched=cpu;untouched.eax=229;auto before=untouched;
        NFS2_ASSERT(!nfs3hp::resolveWebFogText(app,untouched) && !std::memcmp(&untouched,&before,sizeof(before)));
        auto event=[&](unsigned pc) {auto before=cpu;bool result=nfs3hp::fogMenuEvent(app,cpu,pc);NFS2_ASSERT(!std::memcmp(&before,&cpu,sizeof(cpu)));return result;};
        auto commits=[] {return MAIN_THREAD_EM_ASM_INT({return Module.fogMenuCommits.length;});};
        for(unsigned level=0;level<5;++level) {
            NFS2_ASSERT(!event(0x448440));NFS2_ASSERT(u(draft)==unsigned(win32::webFogLevel()));
            // Native generic list writes only the redirected draft, never the boolean.
            u(draft)=level;NFS2_ASSERT(u(0x6fd1d4)==(win32::webFogLevel()!=win32::FogLevel::Off));
            u(0x7a3a54)=1;u(0x559234)=1;u(0x7a3a64)=99;
            NFS2_ASSERT(event(0x44854f));NFS2_ASSERT(unsigned(win32::webFogLevel())==level && u(0x6fd1d4)==unsigned(level!=0));
            NFS2_ASSERT(u(0x7a3a64)==unsigned(level!=0));
            event(0x448440);NFS2_ASSERT(u(draft)==level);u(draft)=(level+1)%5;
            u(0x7a3a64)=99;event(0x4484e8);NFS2_ASSERT(!event(0x44854f) && u(draft)==level && unsigned(win32::webFogLevel())==level);
            NFS2_ASSERT(u(0x7a3a64)==unsigned(level!=0));
            // Advanced child Done stays provisional; parent cancellation restores it.
            event(0x448440);event(0x448610);u(draft)=(level+2)%5;NFS2_ASSERT(!event(0x4487c8));
            NFS2_ASSERT(unsigned(win32::webFogLevel())==level);event(0x4484e8);event(0x44854f);NFS2_ASSERT(u(draft)==level);
            event(0x448440);u(draft)=(level+1)%5;event(0x448610);u(draft)=(level+2)%5;
            event(0x4487b1);event(0x4487c8);NFS2_ASSERT(u(draft)==(level+1)%5);event(0x4484e8);event(0x44854f);
            // Pause menu has a separate native cancellation path.
            event(0x44d2a0);u(draft)=(level+1)%5;event(0x44d466);NFS2_ASSERT(!event(0x44d4b7));
            NFS2_ASSERT(unsigned(win32::webFogLevel())==level);
            u(0x6fd1d4)=9;event(0x431c21);NFS2_ASSERT(u(0x6fd1d4)==unsigned(level!=0));
            event(0x448440);u(0x559234)=0;NFS2_ASSERT(event(0x44854f));NFS2_ASSERT(u(0x7a3a64)==0);

            // The sole visible selector is in Advanced. Child Done must not save.
            const auto count=commits();const unsigned next=(level+1)%5;
            u(0x559234)=1;
            event(0x448440);event(0x448610);u(draft)=next;
            NFS2_ASSERT(!event(0x4487c8) && commits()==count);
            NFS2_ASSERT(unsigned(win32::webFogLevel())==level);
            // Returning to Advanced retains the provisional selection. Escape uses
            // its pinned cancellation branch and restores that child's entry state.
            event(0x448610);NFS2_ASSERT(u(draft)==next);u(draft)=(next+1)%5;
            event(0x4487b1);NFS2_ASSERT(!event(0x4487c8) && u(draft)==next && commits()==count);
            NFS2_ASSERT(event(0x44854f) && commits()==count+1);
            NFS2_ASSERT(unsigned(win32::webFogLevel())==next && u(0x6fd1d4)==unsigned(next!=0) && u(0x7a3a64)==unsigned(next!=0));
            event(0x448440);NFS2_ASSERT(u(draft)==next);event(0x448610);u(draft)=level;
            event(0x4487b1);event(0x4487c8);NFS2_ASSERT(u(draft)==next);
            // Parent Done after child Cancel must commit the restored value.
            NFS2_ASSERT(event(0x44854f) && commits()==count+2 && unsigned(win32::webFogLevel())==next);
            event(0x448440);event(0x448610);u(draft)=level;event(0x4487c8);
            event(0x4484e8);NFS2_ASSERT(!event(0x44854f) && commits()==count+2);
            NFS2_ASSERT(unsigned(win32::webFogLevel())==next && u(draft)==next);
            event(0x448440);NFS2_ASSERT(u(draft)==next);event(0x4484e8);event(0x44854f);
        }
        std::puts("FOG-MENU-PASS: five-entry binding/navigation; nested Advanced Done/Cancel/Escape, parent confirm/cancel/reopen, commit counts, boolean/cache synchronization and CPU preservation; no game/UI/browser");
    }
    SDL_Quit();return 0;
}
