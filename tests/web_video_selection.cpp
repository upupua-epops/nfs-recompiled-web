// Isolated translated fragments + synthetic memory. Never game main or startup.
#include <video_selection_fixture.h>
#include <winapi/glide2x.h>
#include <SDL3/SDL.h>
#include <cstdio>
#include <vector>

class SelectionApp : public win32::WinApplication {
public: SelectionApp():WinApplication("selection-fixture",0x400000,{{nullptr,0x400000,0x800000}}) {}
};
namespace voodoo2a {void sub_aa4c60(win32::WinApplication*,x86::CPU&) {NFS2_ASSERT(false);}}

int main(int argc,char** argv)
{
    using namespace video_fixture;
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    {
        SelectionApp app;win32::MemMap stack(16384);x86::CPU cpu{};
        cpu.init(0,0);cpu.esp=stack.getBlockStart()+12000;
        const unsigned info=0x440000,table=0xab3018,menu=0x442000;
        auto set=[&](unsigned a,unsigned n){app.getMemory<x86::reg32>(a)=n;};
        auto get=[&](unsigned a)->unsigned{return app.getMemory<x86::reg32>(a);};
        set(0x7a3a5c,info);set(info+0x3c,16);set(info+0x40,table);
        for (unsigned i=0;i<16;++i) {
            unsigned row=table+(i+1)*40;const auto& r=rows[i];
            set(row,r.width);set(row+4,r.height);set(row+8,r.bits);set(row+16,r.flags);
            set(row+20,r.color);set(row+24,r.aux);
            set(0xab32e8+(i+1)*4,r.glide);
        }
        NFS2_ASSERT(nfs3hp::constrainWebVideoModes(app,info));
        app.registerMethod(0x448210,{"isolated mode insertion",&Methods::sub_448210});
        auto call=[&](win32::MethodPtr fn){auto before=cpu.esp;cpu.esp-=4;fn(&app,cpu);NFS2_ASSERT(!cpu.terminate && cpu.esp==before);};
        call(&Methods::sub_448320); // Actual enumeration/predicate/insertion fragments.
        unsigned count=get(0xa18260);NFS2_ASSERT(count==5);
        unsigned wide=~0u;
        for (unsigned i=0;i<count;++i) {
            unsigned entry=0xa18330+i*0x114,id=get(entry);
            NFS2_ASSERT(id>=1 && id<=16 && get(entry+4)==rows[id-1].width && get(entry+8)==rows[id-1].height);
            std::printf("ENUM menu=%u native=%u %ux%u Glide=0x%x\n",i,id,get(entry+4),get(entry+8),rows[id-1].glide);
            if(get(entry+4)==856) wide=i;
        }
        NFS2_ASSERT(wide==count-1);
        set(0x6fbc18,640|(480<<16));
        cpu.eax=menu;app.getMemory<x86::reg16>(menu+0x18)=0;app.getMemory<x86::reg16>(menu+0x1a)=0;
        set(0x604ee0,5);
        set(0xa1825c,wide);adapted=false;call(&Methods::sub_4484bc);
        NFS2_ASSERT(get(0x6fbc18)==0x7fff7fff && get(0x6fd1e4)==856);
        call(&Methods::sub_448394);
        NFS2_ASSERT(get(0x6fd1e4)==800 && get(0x6fd1e8)==600);
        std::puts("BASELINE-REPRODUCED: native Done on last 856 row writes maximum sentinel; reopening selects 800x600");
        adapted=true;
        // Extend into owned memory, leaving original DLL-adjacent bytes untouched.
        std::memset(&app.getMemory<void>(table+17*40),0xcd,40);
        NFS2_ASSERT(nfs3hp::extendWebVideoModes(app,info));
        NFS2_ASSERT(nfs3hp::constrainWebVideoModes(app,info));
        const auto extended=get(info+0x40);
        if (argc>1 && !std::strcmp(argv[1],"invalid-driver-id")) {
            cpu.eax=18;DriverReads::read_aa5200(&app,cpu);return 99;
        }
        set(0xa18260,0);call(&Methods::sub_448320);count=get(0xa18260);NFS2_ASSERT(count==6);
        const auto handle=app.videoModesHandle;
        NFS2_ASSERT(nfs3hp::extendWebVideoModes(app,info) && app.videoModesHandle==handle);
        NFS2_ASSERT(get(table+17*40)==0xcdcdcdcd);
        // Native availability can change; refresh the owned copy without
        // reallocating it or re-enabling an unavailable original mode.
        set(table+40+16,3);NFS2_ASSERT(nfs3hp::extendWebVideoModes(app,info));
        NFS2_ASSERT(get(extended+40+16)==3 && app.videoModesHandle==handle);
        set(table+40+16,1);NFS2_ASSERT(nfs3hp::extendWebVideoModes(app,info));
        NFS2_ASSERT(get(extended+40+16)==1 && get(extended+17*40)==1280);
        auto expectedMode=[](unsigned id) {
            NFS2_ASSERT(id>=1 && id<=17);
            return id==17 ? Row{1280,720,16,1,2,1,win32::glide2x::WebResolution1280x720} : rows[id-1];
        };
        for (unsigned repeat=0;repeat<2;++repeat) for (unsigned i=0;i<count;++i) {
            unsigned row=0xa18330+i*0x114,id=get(row),width=get(row+4),height=get(row+8);
            set(0xa1825c,i);cpu.eax=menu;call(&Methods::sub_4484bc);
            NFS2_ASSERT(get(0x6fd1e4)==width && get(0x6fd1e8)==height);
            call(&Methods::sub_448394);
            NFS2_ASSERT(get(0xa1825c)==i && get(0x6fd1e4)==width && get(0x6fd1e8)==height);
            call(&Methods::sub_448374);NFS2_ASSERT(cpu.eax==id); // Actual race-entry ID getter.
            const auto mode=expectedMode(id);
            // Actual five driver instructions, with generated base adaptation.
            cpu.eax=id;DriverReads::read_aa5200(&app,cpu);NFS2_ASSERT(cpu.eax==mode.glide);
            cpu.edi=id;DriverReads::read_aa5338(&app,cpu);NFS2_ASSERT(cpu.edi==mode.glide);
            cpu.eax=id*5;DriverReads::read_aa5239(&app,cpu);NFS2_ASSERT(cpu.edx==width);
            DriverReads::read_aa5240(&app,cpu);NFS2_ASSERT(cpu.eax==height);
            cpu.eax=id*5;cpu.ebp=2;DriverReads::read_aa51c9(&app,cpu);
            NFS2_ASSERT(cpu.flags.cf==(2<mode.aux) && cpu.flags.zf==(2==mode.aux));
            win32::VideoLayout applied;
            NFS2_ASSERT(win32::glide2x::resolveVideoMode(mode.glide,applied));
            NFS2_ASSERT(applied.width==width && applied.height==height);
            // Native configuration byte snapshot/restore only, not IndexedDB.
            std::vector<unsigned char> saved(0x20f0);
            std::memcpy(saved.data(),&app.getMemory<void>(0x6fbb40),saved.size());
            unsigned short savedWidth=0;std::memcpy(&savedWidth,saved.data()+0xd8,sizeof(savedWidth));
            NFS2_ASSERT(savedWidth==width);
            set(0x6fbc18,0);std::memcpy(&app.getMemory<void>(0x6fbb40),saved.data(),saved.size());
            call(&Methods::sub_448394);
            NFS2_ASSERT(get(0xa1825c)==i && get(0x6fd1e4)==width && get(0x6fd1e8)==height);
            std::printf("ROUNDTRIP-PASS menu=%u native=%u %ux%u enum=0x%x applied=%ux%u\n",i,id,width,height,mode.glide,applied.width,applied.height);
        }
        // The native scalar control is independent of the resolution index.
        for(unsigned level=0;level<4;++level) {
            cancel=false;set(0xa1825c,2);set(0x6fbc28,level);cpu.eax=menu;call(&Methods::sub_4484bc);
            call(&Methods::sub_448394);NFS2_ASSERT(get(0x6fbc28)==level);
            std::vector<unsigned char> snapshot(0x20f0);
            std::memcpy(snapshot.data(),&app.getMemory<void>(0x6fbb40),snapshot.size());
            unsigned serialized=99;std::memcpy(&serialized,snapshot.data()+0xe8,4);NFS2_ASSERT(serialized==level);
            set(0x6fbc28,99);std::memcpy(&app.getMemory<void>(0x6fbb40),snapshot.data(),snapshot.size());
            NFS2_ASSERT(get(0x6fbc28)==level);
        }
        std::puts("VIEW-DISTANCE-MENU-PASS: Full/Far/Medium/Close survive actual Done/reopen and native config bytes; no real UI input or Safari persistence claimed");
        // Cancellation restores the complete native Graphics backup, including distance.
        set(0x6fbc28,2);
        const auto pref=get(0x6fbc18),w=get(0x6fd1e4),h=get(0x6fd1e8);
        for(unsigned i=0;i<16;++i)set(0x6627b0+i*4,get(0x6fbc10+i*4));
        set(0x6fbc28,0);set(0xa1825c,0);cancel=true;cpu.eax=menu;call(&Methods::sub_4484bc);
        NFS2_ASSERT(get(0x6fbc18)==pref && get(0x6fd1e4)==w && get(0x6fd1e8)==h);
        NFS2_ASSERT(get(0x6fbc28)==2);
        // With 856 unavailable, preserve the earlier four-mode selection flow.
        cancel=false;set(extended+11*40+16,3);set(extended+17*40+16,3);set(0xa18260,0);call(&Methods::sub_448320);
        NFS2_ASSERT(get(0xa18260)==4);set(0xa1825c,3);cpu.eax=menu;
        call(&Methods::sub_4484bc);call(&Methods::sub_448394);
        NFS2_ASSERT(get(0x6fd1e4)==800 && get(0x6fd1e8)==600);
        NFS2_ASSERT(get(extended+14*40)==1280 && get(extended+14*40+4)==1200);
        for (unsigned code : {9u,12u,13u,14u,15u,255u,0x10001u}) {win32::VideoLayout l;NFS2_ASSERT(!win32::glide2x::resolveVideoMode(code,l));}
        app.freeResource(app.videoModesHandle);
        NFS2_ASSERT(!app.videoModesHandle && !win32::MemMap::containsRange(extended,1));
        NFS2_ASSERT(get(info+0x3c)==16 && get(info+0x40)==table);
        std::puts("SELECTION-CONTRACT-PASS: baseline, six modes twice, saved config bytes, five driver instructions, private enum, cancel, legacy regressions and owned table release; no game startup");
    }
    SDL_Quit();return 0;
}
