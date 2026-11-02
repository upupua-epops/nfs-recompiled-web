// Real SDL keyboard translation -> GetMessageA VM reentry -> DispatchMessageA.
// Controlled WndProc double, not the native menu and not a real keyboard test.
#include <lib/winapp.h>
#include <lib/thread.h>
#include <lib/window.h>
#include <lib/pauseaudit.h>
#include <winapi/user32.h>
#include <atomic>
#include <memory>
#include <cstdio>
static x86::reg8 image[4096]{};
static SDL_Semaphore *started,*queued,*received;
static std::atomic<unsigned> delivered{0};
static constexpr unsigned keys[]={38,40,38,40,13,27,38,40,13,27};
static constexpr SDL_Keycode symbols[]={SDLK_UP,SDLK_DOWN,SDLK_UP,SDLK_DOWN,SDLK_RETURN,SDLK_ESCAPE,SDLK_UP,SDLK_DOWN,SDLK_RETURN,SDLK_ESCAPE};
extern "C" const char* nfs_pause_snapshot();
class App:public win32::WinApplication{
public:App():WinApplication("pause-input-fixture.exe",0x400000,{{image,0x400000,4096}}){enableFairExecutionAdmission(queued);}
};
static void handler(win32::WinApplication* app,x86::CPU& cpu){
    NFS2_ASSERT(app->executionContextHeld(cpu));const auto n=delivered.load();
    NFS2_ASSERT(n<std::size(keys) && app->getMemory<uint32_t>(cpu.esp+8)==256 && app->getMemory<uint32_t>(cpu.esp+12)==keys[n]);
    ++delivered;cpu.eax=0;cpu.esp+=20; // correct WndProc stdcall return + four args
}
static void input(win32::WinApplication* app,x86::CPU& cpu){
    SDL_SignalSemaphore(started);
    while(delivered.load()<std::size(keys)){win32::MSG m{};
        NFS2_ASSERT(win32::user32::GetMessageA(app,cpu,&m,0,0,0));
        if(m.message==258)continue; // normal Return/Escape WM_CHAR companion
        NFS2_ASSERT(app->executionContextHeld(cpu));
        win32::user32::DispatchMessageA(app,cpu,&m);
        SDL_SignalSemaphore(received);
    }
    cpu.eax=0;
}
static void parent(win32::WinApplication* app,x86::CPU& cpu){
    auto consumer=std::make_unique<win32::Thread>(app,0x70002000,0,0);
    app->unlockContext(cpu);NFS2_ASSERT(SDL_WaitSemaphoreTimeout(started,10000));app->lockContext(cpu);
    for(unsigned i=0;i<std::size(keys);++i){
        while(SDL_TryWaitSemaphore(queued)){} // drain diagnostic notifications only
        SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=symbols[i];e.key.down=true;
        e.key.scancode=i%2?SDL_SCANCODE_DOWN:SDL_SCANCODE_UP;NFS2_ASSERT(SDL_PushEvent(&e));
        // Acknowledgement occurs inside actual ticket allocation while the
        // parent owns the VM, not after an arbitrary sleep.
        NFS2_ASSERT(SDL_WaitSemaphoreTimeout(queued,10000));
        NFS2_ASSERT(delivered==i);app->unlockContext(cpu);
        NFS2_ASSERT(SDL_WaitSemaphoreTimeout(received,10000));app->lockContext(cpu);
        NFS2_ASSERT(delivered==i+1);
    }
    app->unlockContext(cpu);consumer.reset();app->lockContext(cpu);cpu.eax=0;
}
int main(){
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));started=SDL_CreateSemaphore(0);queued=SDL_CreateSemaphore(0);received=SDL_CreateSemaphore(0);
    win32::pauseaudit::enable();win32::pauseaudit::phase(3);
    {App app;win32::WindowClass wc(0x70003000);
        app.registerMethod(0x70001000,{"pause-like VM owner",parent});app.registerMethod(0x70002000,{"real SDL event consumer",input});app.registerMethod(0x70003000,{"WndProc ABI test double",handler});
        x86::CPU cpu{};app.runThread(cpu,0x70001000);NFS2_ASSERT(delivered==std::size(keys));}
    std::printf("PAUSE-INPUT-AUDIT:%s\n",nfs_pause_snapshot());
    SDL_DestroySemaphore(started);SDL_DestroySemaphore(queued);SDL_DestroySemaphore(received);SDL_Quit();
    std::puts("PAUSE-INPUT-PASS: 10 SDL navigation key-downs, real SDL-to-WM/GetMessage/Dispatch, VM FIFO ordering, WndProc stdcall; no native game/menu, real keyboard or race validation claimed");
}
