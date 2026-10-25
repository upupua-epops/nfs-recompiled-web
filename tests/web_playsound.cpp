#include <lib/playsound.h>
#include <winapi/kernel32.h>
#include <winapi/winmm.h>
#include <winapi/wrapper.h>
#include <emscripten/emscripten.h>
#include <emscripten/threading.h>
#include <cstdio>
#include <cstring>
#include <vector>
class SoundTest : public win32::WinApplication {
public:
    SoundTest(const std::vector<win32::Section>& sections):WinApplication("sound-test",0x400000,sections){}
};
int main() {
    bool node=EM_ASM_INT({return typeof process==='object' && !!process.versions?.node;});
    if(node) SDL_SetHint(SDL_HINT_AUDIO_DRIVER,"dummy");
    NFS2_ASSERT(SDL_Init(SDL_INIT_AUDIO | SDL_INIT_EVENTS));
    using namespace win32;
    using winmm::PlaySoundA;
    x86::CPU cpu{};
    {
        // One second of unsigned PCM silence. All fixture bytes are synthetic.
        std::vector<x86::reg8> wave(8044,128);
        auto w16=[&](unsigned n,unsigned v){wave[n]=v;wave[n+1]=v>>8;};
        auto w32=[&](unsigned n,unsigned v){for(unsigned b=0;b<4;++b)wave[n+b]=v>>(8*b);};
        std::memcpy(wave.data(),"RIFF",4);w32(4,8036);std::memcpy(wave.data()+8,"WAVEfmt ",8);
        w32(16,16);w16(20,1);w16(22,1);w32(24,8000);w32(28,8000);w16(32,1);w16(34,8);
        std::memcpy(wave.data()+36,"data",4);w32(40,8000);
        SoundTest app({{wave.data(),0x400000,unsigned(wave.size())}});
        app.configureResources(0x400000,wave.size(),0x400000);
        Packed<const void> sound(0x400000);
        NFS2_ASSERT(!PlaySoundA(&app,cpu,Packed<const void>(0xffffffff),0,7));
        NFS2_ASSERT(!PlaySoundA(&app,cpu,sound,0,4)); // Sync memory mode is unsupported.
        MemMap stack(4096);cpu.esp=stack.getBlockStart();
        app.getMemory<DWORD>(cpu.esp+4)=sound;
        app.getMemory<DWORD>(cpu.esp+8)=0;
        app.getMemory<DWORD>(cpu.esp+12)=7;
        Wrapper<decltype(&PlaySoundA), &PlaySoundA>::stdcall(&app,cpu);
        NFS2_ASSERT(cpu.eax && cpu.esp==stack.getBlockStart()+16);
        auto* owned=dynamic_cast<PlaySoundStream*>(app.getResource(app.playSoundHandle));
        NFS2_ASSERT(owned && owned->stream && SDL_GetAudioStreamQueued(owned->stream)>0);
        auto* original=owned->stream;
        for(DWORD unsupported: {23u,15u,0x20001u,0x40005u,0x10001u})
            NFS2_ASSERT(!PlaySoundA(&app,cpu,sound,0,unsupported) && owned->stream==original);
        NFS2_ASSERT(!PlaySoundA(&app,cpu,sound,1,7) && owned->stream==original);
        app.getMemory<x86::reg32>(0x400004)=0xffffffff;
        NFS2_ASSERT(!PlaySoundA(&app,cpu,sound,0,7) && owned->stream==original);
        app.getMemory<x86::reg32>(0x400004)=8036;
        NFS2_ASSERT(PlaySoundA(&app,cpu,sound,0,7) && owned->stream!=original);
        NFS2_ASSERT(SDL_PauseAudioStreamDevice(owned->stream));
        SDL_AudioSpec spec{SDL_AUDIO_U8,1,8000};
        SDL_AudioSpec output{};
        NFS2_ASSERT(SDL_GetAudioStreamFormat(owned->stream,nullptr,&output));
        std::memset(&app.getMemory<void>(0x400000+44),0,8000); // Caller storage may now change.
        std::vector<x86::reg8> copied(8000);
        int received=SDL_GetAudioStreamData(owned->stream,copied.data(),copied.size());
        NFS2_ASSERT(received>0);
        for(int i=0;i<received;++i)NFS2_ASSERT(copied[i]==(output.format==SDL_AUDIO_U8?128:0)); // SDL owns a copy, not the guest pointer.
        // Stopping PlaySound must leave another SDL/game audio stream alone.
        auto* other=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
        NFS2_ASSERT(other && SDL_PutAudioStreamData(other,copied.data(),received));
        int otherBytes=SDL_GetAudioStreamQueued(other);
        NFS2_ASSERT(PlaySoundA(&app,cpu,Packed<const void>(0),0,0) && !owned->stream);
        NFS2_ASSERT(SDL_GetAudioStreamQueued(other)==otherBytes);
        SDL_DestroyAudioStream(other);
        std::puts("PLAYSOUND-OWNERSHIP-INTERRUPTION-PASS");
    }
    {
        // Read the local PE as data, never execute it. Extract only its resource
        // section, then use the actual translated resource APIs for SNAP.WAV.
        auto* file=std::fopen("/test-modern.exe","rb");NFS2_ASSERT(file);
        std::fseek(file,0,SEEK_END);auto length=std::ftell(file);std::rewind(file);
        std::vector<x86::reg8> pe(static_cast<size_t>(length));
        NFS2_ASSERT(std::fread(pe.data(),1,pe.size(),file)==pe.size());std::fclose(file);
        auto u32=[&](size_t n){DWORD v;NFS2_ASSERT(n+4<=pe.size());std::memcpy(&v,pe.data()+n,4);return v;};
        auto u16=[&](size_t n){WORD v;NFS2_ASSERT(n+2<=pe.size());std::memcpy(&v,pe.data()+n,2);return v;};
        auto header=u32(0x3c),table=header+24+u16(header+20);DWORD base=0,size=0,offset=0;
        for(unsigned n=0;n<u16(header+6);++n){unsigned s=table+40*n;NFS2_ASSERT(s+40<=pe.size());
            if(!std::memcmp(pe.data()+s,".rsrc",5)){base=0x400000+u32(s+12);size=u32(s+16);offset=u32(s+20);break;}}
        NFS2_ASSERT(base==0xa37000 && offset<=pe.size() && size<=pe.size()-offset);
        SoundTest app({{pe.data()+offset,base,size}});app.configureResources(base,size,0x400000);
        MemMap name(4096);std::strcpy(&app.getMemory<char>(name.getBlockStart()),"SNAP.WAV");
        auto resource=kernel32::FindResourceA(&app,cpu,1,Packed<const char>(name.getBlockStart()),Packed<const char>(10));
        NFS2_ASSERT(resource && kernel32::SizeofResource(&app,cpu,1,resource)==3240);
        auto address=kernel32::LoadResource(&app,cpu,1,resource);
        NFS2_ASSERT(PlaySoundA(&app,cpu,Packed<const void>(address),0,7));
        auto* owned=dynamic_cast<PlaySoundStream*>(app.getResource(app.playSoundHandle));
        int queued=SDL_GetAudioStreamQueued(owned->stream);NFS2_ASSERT(queued>0);
        if(!node){
            MAIN_THREAD_EM_ASM({document.getElementById('status').textContent='Click Enable audio if needed; listen for the camera sound.';});
            // Technical observation only; audible quality is judged by the user.
            SDL_Delay(2500);
        }else SDL_Delay(500);
        NFS2_ASSERT(SDL_GetAudioStreamQueued(owned->stream)==0);
        std::printf("PLAYSOUND-REAL-RESOURCE-CONSUMED-PASS driver=%s queuedInitially=%d; audible correctness NOT validated\n",SDL_GetCurrentAudioDriver(),queued);
        NFS2_ASSERT(PlaySoundA(&app,cpu,Packed<const void>(0),0,0));
    }
    SDL_Quit();std::puts("PLAYSOUND-TEST-PASS");return 0;
}
