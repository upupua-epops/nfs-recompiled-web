// Actual translated range/LOD instructions and read-only telemetry, no game main.
#include <web_visibility.h>
#include <native_visibility.h>
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <lib/diagnosticsnapshot.h>
#include <condition_variable>
#include <mutex>
#include <thread>
extern "C" const char* nfs_web_visibility_snapshot();

class VisibilityApp:public win32::WinApplication {
public:VisibilityApp():WinApplication("visibility-probe",0x400000,{{nullptr,0x400000,0x800000}}){}
};
int main() {
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    {
        win32::DiagnosticSnapshot<64> shared;char out[64];
        using Result=win32::DiagnosticSnapshot<64>::Result;
        NFS2_ASSERT(shared.read(out,sizeof(out))==Result::Empty);
        NFS2_ASSERT(shared.publish("old",3));
        std::mutex mutex;std::condition_variable condition;bool entered=false,released=false;
        std::thread writer([&]{shared.publish("new coherent snapshot",21,[&]{
            std::unique_lock<std::mutex> lock(mutex);entered=true;condition.notify_all();condition.wait(lock,[&]{return released;});
        });});
        {std::unique_lock<std::mutex> lock(mutex);condition.wait(lock,[&]{return entered;});}
        NFS2_ASSERT(shared.read(out,sizeof(out))==Result::Busy); // Explicit interleaving, no sleeps.
        {std::lock_guard<std::mutex> lock(mutex);released=true;}condition.notify_all();writer.join();
        NFS2_ASSERT(shared.read(out,sizeof(out))==Result::Ready && std::strcmp(out,"new coherent snapshot")==0);
        NFS2_ASSERT(shared.read(out,2)==Result::TooSmall && !shared.publish(out,64));
        std::puts("SNAPSHOT-CONCURRENCY-PASS: controlled active writer, nonblocking reader, coherent completion, fixed capacity; no browser or game");
    }
    {
        VisibilityApp app;win32::MemMap stack(4096);x86::CPU cpu{};
        auto u=[&](unsigned pc,unsigned v){app.getMemory<x86::reg32>(pc)=v;};
        auto f=[&](unsigned pc,float v){app.getMemory<float>(pc)=v;};
        auto read=[&](unsigned pc){return float(app.getMemory<float>(pc));};
        std::memcpy(&app.getMemory<unsigned char>(0x41d6e4),visibility_fixture::ranges,256);
        std::memcpy(&app.getMemory<unsigned char>(0x536ce4),visibility_fixture::scale,8);
        u(0x5dd0dc,2);u(0x5dd830,0x5dd0e0);u(0x5dd83c,119);
        const unsigned cutoff[]={500,500,275,200},nearLod[]={500,110,61,44},farLod[]={500,150,83,60};
        unsigned setups=0,lodCases=0;
        for(unsigned level=0;level<4;++level) for(unsigned night=0;night<2;++night)
        for(unsigned mode=0;mode<2;++mode) for(unsigned mirror=0;mirror<3;++mirror) {
            u(0x6fbc28,level);u(0x6fd4c8,night);u(0x6fd3b0,mode);u(0x6fd1d8,mirror);
            cpu.init(0,0);cpu.esp=stack.getBlockStart()+2048;
            visibility_fixture::Methods::sub_41d620(&app,cpu);++setups;
            const unsigned offset=level*64+night*32+mode*16;
            auto word=[&](unsigned n){unsigned short value;std::memcpy(&value,visibility_fixture::ranges+n,2);return value;};
            NFS2_ASSERT(read(0x5dd110)==word(offset) && read(0x5dd114)==word(offset+2));
            NFS2_ASSERT(read(0x5dd120)==word(offset+4) && read(0x5dd124)==word(offset+6));
            const unsigned second=offset+8+(mode==1 ? 0 : std::min(mirror,3-level)*64);
            NFS2_ASSERT(read(0x5dd164)==word(second) && read(0x5dd168)==word(second+2));
            if(!night && !mode) {
                NFS2_ASSERT(read(0x5dd114)==cutoff[level] && read(0x5dd120)==nearLod[level] && read(0x5dd124)==farLod[level]);
                for(float distance:{0.f,float(nearLod[level]),float(nearLod[level]+1),float(farLod[level]),float(farLod[level]+1)}) {
                    cpu.init(0,0);cpu.esp=stack.getBlockStart()+2048;
                    f(cpu.esp+4,distance*distance);
                    visibility_fixture::Methods::sub_41aa60(&app,cpu);++lodCases;
                    const unsigned expected=distance>farLod[level] ? 0 : distance>nearLod[level] ? 1 : 2;
                    NFS2_ASSERT(cpu.eax==expected);
                }
            }
        }
        u(0x6fbc28,2);u(0x6fbc2c,0);u(0x6fbc1c,0);
        u(0x6fd4c8,0);u(0x6fd3b0,0);u(0x6fd1d8,0);
        cpu.init(0,0);cpu.esp=stack.getBlockStart()+2048;
        visibility_fixture::Methods::sub_41d620(&app,cpu);
        nfs3hp::VisibilityTrace trace;cpu.init(0,0);cpu.ebp=stack.getBlockStart()+1024;
        u(cpu.ebp-0x24,0x400100);u(0x400100,0xffff0001);
        const auto image=std::vector<unsigned char>(&app.getMemory<unsigned char>(0x400000),&app.getMemory<unsigned char>(0x400000)+0x800000);
        auto observe=[&](unsigned pc,uint64_t time=0) {
            const auto before=cpu;trace.observe(app,cpu,pc,time);
            NFS2_ASSERT(!std::memcmp(&before,&cpu,sizeof(cpu)));
        };
        observe(0x41cdc0);
        cpu.edi=UINT32_MAX;observe(0x41ce1d);
        cpu.edi=1;observe(0x41ce26);f(cpu.ebp-0x20,300*300);cpu.flags.cf=1;observe(0x41ce6a);
        cpu.edi=2;observe(0x41ce26);cpu.flags.cf=0;observe(0x41ce6a);cpu.flags.zf=0;observe(0x41ce85);
        for(unsigned lod=0;lod<3;++lod) {
            cpu.edi=3+lod;observe(0x41ce26);cpu.eax=lod;observe(0x41ceb5);
            cpu.flags.zf=lod==1;observe(0x41cf47);
        }
        observe(0x41d17d);
        const auto c=trace.totals();
        NFS2_ASSERT(c.candidates==5 && c.distance==1 && c.geometry==1 && c.bufferReject==1 && c.accepted==2);
        NFS2_ASSERT(c.listEntries==1 && c.listExcluded==1);
        NFS2_ASSERT(c.lod[0]==1 && c.lod[1]==1 && c.lod[2]==1);
        NFS2_ASSERT(c.lodAuto==3 && c.lodForced==0);
        // The only synthetic-memory edit during the observer test was this local input.
        std::vector<unsigned char> after(&app.getMemory<unsigned char>(0x400000),&app.getMemory<unsigned char>(0x400000)+0x800000);
        NFS2_ASSERT(image==after);
        u(0x400100,0x00000001);cpu.eax=0;observe(0x41ceb5);
        NFS2_ASSERT(trace.totals().lodForced==1);
        for(unsigned i=1;i<=180;++i) {
            if(i==100) {
                u(0x6fbc28,0);auto setup=cpu;setup.esp=stack.getBlockStart()+2048;
                visibility_fixture::Methods::sub_41d620(&app,setup);
            }
            observe(0x41cdc0,i*5000);observe(0x41d17d,i*5000);
        }
        NFS2_ASSERT(trace.reports()>12 && trace.recentWindows()==6);
        const auto recent=trace.recentJSON(900000);
        NFS2_ASSERT(recent.find("\"viewLevel\":0")!=std::string::npos && recent.find("\"cutoff\":500")!=std::string::npos);
        NFS2_ASSERT(recent.find("\"endMs\":900000")!=std::string::npos && recent.find("\"endMs\":5000,")==std::string::npos);
        std::printf("VISIBILITY-LONG-JSON:%s\n",nfs_web_visibility_snapshot());
        // A late change must not relabel the earlier accumulated decisions.
        nfs3hp::VisibilityTrace epochs;
        auto setupRange=[&](unsigned level) {
            u(0x6fbc28,level);auto setup=cpu;setup.esp=stack.getBlockStart()+2048;
            visibility_fixture::Methods::sub_41d620(&app,setup);
        };
        setupRange(2);
        for(auto time:{0u,1000u}) {
            epochs.observe(app,cpu,0x41cdc0,time);epochs.observe(app,cpu,0x41d17d,time);
        }
        setupRange(0);epochs.observe(app,cpu,0x41cdc0,1500);epochs.observe(app,cpu,0x41d17d,1500);
        NFS2_ASSERT(epochs.reports()==3);
        const auto epochJSON=epochs.recentJSON(1500);
        NFS2_ASSERT(epochJSON.find("\"endMs\":1500,\"views\":[{\"slot\":0,\"block\":0,\"lastFRDIndex\":119,\"viewLevel\":2")!=std::string::npos);
        NFS2_ASSERT(epochJSON.find("\"viewLevel\":0")!=std::string::npos);
        std::printf("VISIBILITY-EPOCH-JSON:%s\n",nfs_web_visibility_snapshot());
        std::printf("VISIBILITY-PASS: %u actual native range setups, %u native LOD boundaries; CPU/image preservation; rejection classes; 15-minute automatic capture, six-window tail and late Full change. No game/browser.\n",setups,lodCases);
    }
    SDL_Quit();return 0;
}
