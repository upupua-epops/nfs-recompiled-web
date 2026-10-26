// Synthetic user data only; exercise the real File backend in a game pthread.
#include <lib/file.h>
#include <SDL3/SDL.h>
#include <emscripten/threading.h>
#include <emscripten/emscripten.h>
#include <vector>
#include <cstring>
#include <cstdio>

int main(int argc, char** argv) {
    using namespace win32;
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    File::setDataDirectory("/game");File::setCdDirectory("/game");
    const bool restore=argc>1 && !std::strcmp(argv[1],"restore");
    if(restore) {
        File input("fedata/config/config.dat",GENERIC_READ,0,OPEN_EXISTING);
        std::vector<unsigned char> data(0x20f0);x86::reg32 count=0;
        NFS2_ASSERT(input && input.read(data.data(),data.size(),&count) && count==data.size());
        NFS2_ASSERT(!std::strcmp(reinterpret_cast<char*>(data.data()+8),"JMG") && data[32]==77);
        std::puts("STORAGE-WORKER-RESTORE-PASS (synthetic fixture, not game UI)");
    } else {
        std::vector<unsigned char> data(0x20f0);data[0]=0xf0;data[1]=0x20;
        std::memcpy(data.data()+8,"JMG",4);data[32]=77;
        { File output("fedata/config/config.dat",GENERIC_WRITE,0,CREATE_ALWAYS);x86::reg32 count=0;
          NFS2_ASSERT(output && output.write(data.data(),data.size(),&count) && count==data.size()); }
        std::vector<unsigned char> specifications(0x960);
        { File output("fedata/stats/carspecs/player1.spc",GENERIC_WRITE,0,CREATE_ALWAYS);x86::reg32 count=0;
          NFS2_ASSERT(output && output.write(specifications.data(),specifications.size(),&count) && count==specifications.size()); }
        std::puts("STORAGE-WORKER-CLOSE-PASS (MEMFS only until IndexedDB confirmation)");
    }
    SDL_Quit();
    MAIN_THREAD_EM_ASM({Module['workerFinished']=true;});
    emscripten_exit_with_live_runtime();
}
