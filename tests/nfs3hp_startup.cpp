// Runs the original translated installation/CD check with controlled path slots.
// No graphics, audio, original Windows binaries or game main are executed.
#include <SDL3/SDL.h>
#include <lib/file.h>
#include <nfs3hp.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>

int main(int argc, char* argv[])
{
    NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
    win32::File::setDataDirectory("/game");
    win32::File::setCdDirectory("/game");
    if (argc > 1 && std::strcmp(argv[1], "--without-cd-marker") == 0)
    {
        // Negative fixture only: remove the MEMFS copy, never a disk original.
        NFS2_ASSERT(std::remove("/game/nfs3.exe") == 0);
    }
    else if (argc > 1) win32::File::setCurrentDirectory(argv[1]);
    int terminated = 0;
    {
        nfs3hp::Application app("nfs3.exe");
        std::ifstream configuration("/game/install.win");
        std::string line;
        unsigned int slot = 0;
        while (std::getline(configuration, line))
        {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) continue;
            NFS2_ASSERT(line.size() < 128 && slot < 40);
            std::memcpy(&app.getMemory<char>(0x7a2634 + slot++ * 128), line.c_str(), line.size() + 1);
        }
        NFS2_ASSERT(slot == 27);
        std::printf("[startup-probe] currentDirectory=%s; mode=%s\n",
                    win32::File::getCurrentDirectory().c_str(),
                    &app.getMemory<char>(0x7a26b4));
        x86::CPU cpu{};
        app.runThread(cpu, 0x4b6320);
        terminated = cpu.terminate;
        std::printf("[startup-probe] installation/CD check returned; terminate=%d\n", terminated);
    }
    SDL_Quit();
    return terminated ? 1 : 0;
}
