#include <SDL3/SDL_main.h>
#include <lib/file.h>
#include <lib/registry.h>
#include <nfs3hp.h>
#include <string>
#ifdef __EMSCRIPTEN__
#include "web_video_modes.h"
#include "web_fog_menu.h"
#include <web_build_info.h>
#endif

static std::string getExeDirectory(const char* argv0)
{
    std::string path(argv0);
    for (auto& c : path)
        if (c == '\\') c = '/';
    auto pos = path.rfind('/');
    if (pos != std::string::npos)
        return path.substr(0, pos + 1);
    return "./";
}

int main(int argc, char* argv[])
{
    if (argc >= 3)
    {
        win32::File::setDataDirectory(argv[1]);
        win32::File::setCdDirectory(argv[2]);
    }
    else if (argc == 2)
    {
        win32::File::setDataDirectory(argv[1]);
        win32::File::setCdDirectory(argv[1]);
    }
    else
    {
        std::string exeDir = getExeDirectory(argv[0]);
        win32::File::setDataDirectory(exeDir.c_str());
        win32::File::setCdDirectory(exeDir.c_str());
    }
    if (!SDL_Init(SDL_INIT_EVENTS|SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_JOYSTICK))
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL initialization failed: %s", SDL_GetError());
        return 1;
    }
#ifdef __EMSCRIPTEN__
    SDL_Log("[build] worker runtime %s; WebGL main-thread proxy via OFFSCREEN_FRAMEBUFFER", NFS_WEB_BUILD_ID);
    SDL_Log("NFS III WebAssembly: SDL initialized; translated game logic, WebGL2, pthreads, SIMD");
#endif
    {
        nfs3hp::Application app("nfs3.exe");
#ifdef NFS3_MODERN_PATCH
        // These are the three fingerprint-checked original DLL inputs staged
        // for this variant. Never resolve an arbitrary path by basename alone.
        NFS2_ASSERT(app.bindLibraryPath("eacsnd.dll", "eacsnd.dll"));
        NFS2_ASSERT(app.bindLibraryPath("drivers\\webglide2\\voodoo2a.dll", "voodoo2a.dll"));
        NFS2_ASSERT(app.bindLibraryPath("drivers\\softtri\\softtria.dll", "softtria.dll"));
#ifdef __EMSCRIPTEN__
        nfs3hp::installWebVideoModes(app);
        nfs3hp::installWebFogMenu(app);
        app.setVideoDiagnostic(&nfs3hp::reportModernVideoMode);
#endif
#endif
        app.addRegistryKey(win32::HKEY_LOCAL_MACHINE, "SOFTWARE\\Electronic Arts\\Need For Speed III", "3D Device Description", new win32::RegistryValue("3Dfx Voodoo 2"));
        app.addRegistryKey(win32::HKEY_LOCAL_MACHINE, "SOFTWARE\\Electronic Arts\\Need For Speed III", "3D Card", new win32::RegistryValue("3Dfx Voodoo 2"));
        //app.addRegistryKey(win32::HKEY_LOCAL_MACHINE, "SOFTWARE\\Electronic Arts\\Need For Speed III", "Thrash Driver", new win32::RegistryValue("softtri"));
        app.addRegistryKey(win32::HKEY_LOCAL_MACHINE, "SOFTWARE\\Electronic Arts\\Need For Speed III", "Thrash Driver", new win32::RegistryValue("voodoo2"));
        app.addRegistryKey(win32::HKEY_LOCAL_MACHINE, "SOFTWARE\\Electronic Arts\\Need For Speed III", "Group", new win32::RegistryValue("3Dfx"));
        app.addRegistryKey(win32::HKEY_LOCAL_MACHINE, "SOFTWARE\\Electronic Arts\\Need For Speed III", "D3D Device", new win32::RegistryValue(x86::reg32(0)));
        app.addRegistryKey(win32::HKEY_LOCAL_MACHINE, "SOFTWARE\\Electronic Arts\\Need For Speed III", "Triple Buffer", new win32::RegistryValue(x86::reg32(0)));
        //app.addRegistryKey(win32::HKEY_LOCAL_MACHINE, "SOFTWARE\\Electronic Arts\\Need For Speed III", "Hardware Acceleration", new win32::RegistryValue(x86::reg32(0)));
        app.addRegistryKey(win32::HKEY_LOCAL_MACHINE, "SOFTWARE\\Electronic Arts\\Need For Speed III", "Hardware Acceleration", new win32::RegistryValue(x86::reg32(1)));
        app.execute();
    }
    SDL_Quit();
    return 0;
}
