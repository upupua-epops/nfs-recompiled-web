// Controlled tests of the real SDL backend. No game resources or racing input.
#include <lib/audio.h>
#include <winapi/dsound/idirectsound.h>
#include <winapi/dsound/idirectsoundbuffer.h>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>

// Only this probe interposes the backend's real lock calls. SDK internals and
// the game retain SDL_LockAudioStream unchanged.
#undef SDL_LockAudioStream
extern "C" bool SDLCALL SDL_LockAudioStream(SDL_AudioStream* stream);

namespace win32 {
namespace com { struct AudioComProbe { static GenericResource* resource(IUnknown* object) { return object->m_resource; } }; }
size_t audioTestPlayingCount(const AudioDevice&);
bool audioTestContains(const AudioDevice&, const AudioBuffer*);
const x86::reg8* audioTestPCM(const AudioBuffer&);
struct AudioGate {
    std::mutex mutex;
    std::condition_variable changed;
    AudioBuffer* target = nullptr;
    bool borrowed = false, attempted = false, done = false, release = false;
    unsigned sequence = 0, callbackExit = 0, operationEnd = 0;
    template<class Predicate> void wait(std::unique_lock<std::mutex>& lock, Predicate ready) {
        // A watchdog for a failed handshake, not an interleaving delay.
        NFS2_ASSERT(changed.wait_for(lock, std::chrono::seconds(5), ready));
    }
};
static std::atomic<AudioGate*> gate{nullptr};
bool audioTestBorrowed(AudioBuffer* source) {
    auto* g = gate.load();
    if (!g || source != g->target) return true;
    std::unique_lock<std::mutex> lock(g->mutex);
    g->borrowed = true; g->changed.notify_all();
    g->wait(lock, [&] { return g->release; });
    // Never dereference a stale baseline pointer or invalidated iterator. The
    // production callback does not contain this hook or early return.
    return false;
}
void audioTestCallbackExited() {
    if (auto* g = gate.load()) {
        std::lock_guard<std::mutex> lock(g->mutex);
        if (g->borrowed) g->callbackExit = ++g->sequence;
        g->changed.notify_all();
    }
}
}

extern "C" bool SDLCALL audioTestLockAudioStream(SDL_AudioStream* stream) {
    if (auto* g = win32::gate.load()) {
        std::lock_guard<std::mutex> lock(g->mutex);
        if (g->borrowed) { g->attempted = true; g->changed.notify_all(); }
    }
    return SDL_LockAudioStream(stream);
}

class AudioTestApp : public win32::WinApplication {
public:
    AudioTestApp():WinApplication("audio-lifecycle-test",0x400000,{}){}
};

int main() {
    using namespace win32;
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    NFS2_ASSERT(SDL_Init(SDL_INIT_AUDIO | SDL_INIT_EVENTS));
    {
    AudioTestApp app;
    enum Operation { Play, Stop, Restart, Release, Cursor, Publish };
    for (auto operation : {Play, Stop, Restart, Release, Cursor, Publish}) {
        AudioDevice device;
        auto* a = new AudioBuffer(&device, &app, 4096);
        auto* b = new AudioBuffer(&device, &app, 4096);
        auto ah = app.allocateResource(a), bh = app.allocateResource(b);
        std::memset(&app.getMemory<void>(a->lock()), 0, 4096); a->unlock(4096);
        std::memset(&app.getMemory<void>(b->lock()), 0, 4096); b->unlock(4096);
        a->play();
        if (operation != Play) b->play();
        if (operation == Restart) b->stop();
        // Pause/join the dummy device, then request the actual SDL stream's get
        // callback explicitly. SDL holds its real stream lock during this call.
        NFS2_ASSERT(SDL_PauseAudioDevice(SDL_GetAudioStreamDevice(device.stream())));
        NFS2_ASSERT(SDL_ClearAudioStream(device.stream()));
        AudioGate control;
        control.target = (operation == Play || operation == Restart) ? a : b;
        gate.store(&control);
        std::thread callback([&] {
            char output[512];
            NFS2_ASSERT(SDL_GetAudioStreamData(device.stream(), output, sizeof(output)) >= 0);
        });
        {
            std::unique_lock<std::mutex> lock(control.mutex);
            control.wait(lock, [&] { return control.borrowed; });
        }
        std::thread mutator([&] {
            switch (operation) {
                case Play: case Restart: b->play(); break;
                case Stop: b->stop(); break;
                case Release: app.freeResource(bh); break;
                case Cursor: (void)b->playStart(); (void)b->playStop(); break;
                case Publish: b->unlock(4); break;
            }
            std::lock_guard<std::mutex> lock(control.mutex);
            control.operationEnd = ++control.sequence;
            control.done = true; control.changed.notify_all();
        });
        {
            std::unique_lock<std::mutex> lock(control.mutex);
            control.wait(lock, [&] { return control.attempted || control.done; });
            NFS2_ASSERT(control.attempted);
            control.release = true; control.changed.notify_all();
        }
        callback.join(); mutator.join(); gate.store(nullptr);
        NFS2_ASSERT(control.callbackExit && control.operationEnd);
        NFS2_ASSERT(control.callbackExit < control.operationEnd);
        std::printf("AUDIO-INTERLEAVE operation=%d callbackExit=%u operationEnd=%u serialized PASS\n",
                    int(operation), control.callbackExit, control.operationEnd);
        if (operation == Release) NFS2_ASSERT(!audioTestContains(device, b));
        a->stop();
        if (operation != Release) { b->stop(); app.freeResource(bh); }
        app.freeResource(ah);
        NFS2_ASSERT(audioTestPlayingCount(device) == 0);
    }
    {
        AudioDevice device;
        auto* buffer = new AudioBuffer(&device, &app, 4096);
        auto handle = app.allocateResource(buffer);
        buffer->play(); buffer->play();
        NFS2_ASSERT(SDL_PauseAudioDevice(SDL_GetAudioStreamDevice(device.stream())));
        NFS2_ASSERT(audioTestPlayingCount(device) == 1u);
        buffer->stop(); buffer->play();
        NFS2_ASSERT(SDL_PauseAudioDevice(SDL_GetAudioStreamDevice(device.stream())));
        NFS2_ASSERT(audioTestPlayingCount(device) == 1);
        buffer->stop(); app.freeResource(handle);
        std::puts("AUDIO-DUPLICATE-PLAY-STOP-RESTART-PASS");
    }
    {
        AudioDevice device;
        auto* buffer=new AudioBuffer(&device,&app,4096);
        auto handle=app.allocateResource(buffer);
        std::memset(&app.getMemory<void>(buffer->lock()),0,4096);buffer->unlock(4096);
        AudioGate live;live.target=buffer;gate.store(&live);
        buffer->play();
        { std::unique_lock<std::mutex> lock(live.mutex);live.wait(lock,[&]{return live.borrowed;}); }
        std::thread stop([&]{
            buffer->stop();
            std::lock_guard<std::mutex> lock(live.mutex);live.operationEnd=++live.sequence;
        });
        { std::unique_lock<std::mutex> lock(live.mutex);live.wait(lock,[&]{return live.attempted;});live.release=true;live.changed.notify_all(); }
        stop.join();gate.store(nullptr);
        NFS2_ASSERT(live.callbackExit && live.callbackExit<live.operationEnd);
        app.freeResource(handle);
        std::puts("AUDIO-LIVE-DEVICE-LAST-STOP-LOCK-ORDER-PASS");
    }
    {
        auto* device=new AudioDevice;
        auto* buffer=new AudioBuffer(device,&app,4096);
        const auto handle=app.allocateResource(buffer);
        auto* staging=&app.getMemory<x86::reg8>(buffer->lock());
        NFS2_ASSERT(buffer->lock()==buffer->getBackBuffer());
        std::vector<x86::reg8> original(audioTestPCM(*buffer),audioTestPCM(*buffer)+4096);
        std::memset(staging,0x5a,4096);
        NFS2_ASSERT(!std::memcmp(audioTestPCM(*buffer),original.data(),4096));
        buffer->unlock(4,4094); // Two bytes at the end, two at the start.
        auto* pcm=audioTestPCM(*buffer);
        NFS2_ASSERT(pcm[0]==0x5a && pcm[1]==0x5a && pcm[4094]==0x5a && pcm[4095]==0x5a);
        NFS2_ASSERT(!std::memcmp(pcm+2,original.data()+2,4092));
        NFS2_ASSERT(buffer->playStop()==4);
        delete device; // Buffer must keep the stream/callback storage alive.
        buffer->play(); buffer->stop();
        app.freeResource(handle);
        std::puts("AUDIO-STAGING-WRAP-DEVICE-LIFETIME-PASS");
    }
    {
        // Exercise real registered COM/stdcall methods and interface-slot reuse.
        com::InitialiseComMemory(&app);
        x86::CPU cpu{}; MemMap stack(4096); const auto sp=stack.getBlockStart();
        auto invoke = [&](x86::reg32 entry, std::initializer_list<x86::reg32> args) {
            cpu.esp=sp;
            unsigned offset=4;
            for(auto arg:args) { app.getMemory<x86::reg32>(sp+offset)=arg; offset+=4; }
            app.dynamic_call(entry,cpu);
            NFS2_ASSERT(cpu.esp==sp+offset);
            return cpu.eax;
        };
        auto dsIndex=com::ComAlloc(&app);
        auto* ds=new (&app.getMemory<void>(dsIndex)) dsound::IDirectSound();
        NFS2_ASSERT(invoke(0x400063,{dsIndex,0,0})==0); // SetCooperativeLevel -> device.
        dsound::DSBUFFERDESC desc{sizeof(dsound::DSBUFFERDESC),0,4096,0,Packed<dsound::WAVEFORMATEX>()};
        auto index=com::ComAlloc(&app);
        auto* sound=new (&app.getMemory<void>(index)) dsound::IDirectSoundBuffer(&app,cpu,ds,&desc);
        auto* backend=dynamic_cast<AudioBuffer*>(com::AudioComProbe::resource(sound));
        auto* device=dynamic_cast<AudioDevice*>(com::AudioComProbe::resource(ds));
        const auto backendHandle=backend->getResourceIndex();

        // Actual guest Lock/Unlock, including both pieces of a wrapped write.
        NFS2_ASSERT(invoke(0x400071,{index,4092,8,sp+1200,sp+1204,sp+1208,sp+1212,0})==0);
        x86::reg32 p1=app.getMemory<x86::reg32>(sp+1200), p2=app.getMemory<x86::reg32>(sp+1208);
        NFS2_ASSERT(app.getMemory<x86::reg32>(sp+1204)==4 && app.getMemory<x86::reg32>(sp+1212)==4);
        NFS2_ASSERT(p1==backend->getBackBuffer()+4092 && p2==backend->getBackBuffer());
        std::memset(&app.getMemory<void>(p1),0x33,4);std::memset(&app.getMemory<void>(p2),0x44,4);
        NFS2_ASSERT(invoke(0x400079,{index,p1,4,p2,4})==0);
        NFS2_ASSERT(audioTestPCM(*backend)[4092]==0x33 && audioTestPCM(*backend)[0]==0x44);
        NFS2_ASSERT(invoke(0x400072,{index,0,0,1})==0);
        auto vtable=app.getMemory<x86::reg32>(index);
        auto release=app.getMemory<x86::reg32>(x86::reg32(vtable)+8);
        NFS2_ASSERT(invoke(0x400001,{index})==2);
        NFS2_ASSERT(invoke(release,{index})==1);
        NFS2_ASSERT(app.getResource(backendHandle)==backend);
        NFS2_ASSERT(SDL_PauseAudioDevice(SDL_GetAudioStreamDevice(device->stream())));
        NFS2_ASSERT(SDL_ClearAudioStream(device->stream()));
        AudioGate releaseGate; releaseGate.target=backend; gate.store(&releaseGate);
        std::thread reading([&] { char bytes[128]; NFS2_ASSERT(SDL_GetAudioStreamData(device->stream(),bytes,sizeof(bytes))>=0); });
        { std::unique_lock<std::mutex> lock(releaseGate.mutex); releaseGate.wait(lock,[&]{return releaseGate.borrowed;}); }
        std::thread releasing([&] {
            NFS2_ASSERT(invoke(release,{index})==0);
            std::lock_guard<std::mutex> lock(releaseGate.mutex);releaseGate.operationEnd=++releaseGate.sequence;
        });
        { std::unique_lock<std::mutex> lock(releaseGate.mutex); releaseGate.wait(lock,[&]{return releaseGate.attempted;});releaseGate.release=true;releaseGate.changed.notify_all(); }
        reading.join();releasing.join();gate.store(nullptr);
        NFS2_ASSERT(releaseGate.callbackExit<releaseGate.operationEnd);
        std::puts("AUDIO-COM-RELEASE-DURING-CALLBACK-PASS");
        const bool retained=app.getResource(backendHandle)!=nullptr;
        std::printf("AUDIO-COM-FINAL-RELEASE retainedBackend=%d stillListed=%d\n",retained,audioTestContains(*device,backend));
        NFS2_ASSERT(!retained && !audioTestContains(*device,backend));
        auto reused=com::ComAlloc(&app);
        NFS2_ASSERT(reused==index);
        new (&app.getMemory<void>(reused)) dsound::IDirectSoundBuffer(&app,cpu,ds,&desc);
        auto newVtable=app.getMemory<x86::reg32>(reused);
        NFS2_ASSERT(invoke(app.getMemory<x86::reg32>(x86::reg32(newVtable)+8),{reused})==0);
        // Primary references must share one interface while alive, then clear
        // their non-owning cache before the interface slot can be reused.
        const auto description=sp+512, result=sp+1024;
        app.getMemory<dsound::DSBUFFERDESC>(description)=dsound::DSBUFFERDESC{
            sizeof(dsound::DSBUFFERDESC),1,0,0,Packed<dsound::WAVEFORMATEX>()};
        NFS2_ASSERT(invoke(0x400060,{dsIndex,description,result,0})==0);
        x86::reg32 primary=app.getMemory<x86::reg32>(result);
        NFS2_ASSERT(invoke(0x400060,{dsIndex,description,result,0})==0);
        NFS2_ASSERT(app.getMemory<x86::reg32>(result)==primary);
        auto primaryTable=app.getMemory<x86::reg32>(primary);
        auto primaryRelease=app.getMemory<x86::reg32>(x86::reg32(primaryTable)+8);
        NFS2_ASSERT(invoke(primaryRelease,{primary})==1);
        NFS2_ASSERT(invoke(primaryRelease,{primary})==0);
        NFS2_ASSERT(invoke(0x400060,{dsIndex,description,result,0})==0);
        NFS2_ASSERT(invoke(primaryRelease,{app.getMemory<x86::reg32>(result)})==0);
        std::puts("AUDIO-COM-RELEASE-REUSE-PRIMARY-CACHE-PASS");
    }
    }
    SDL_Quit();
    std::puts("AUDIO-LIFECYCLE-TEST-PASS");
    return 0;
}
