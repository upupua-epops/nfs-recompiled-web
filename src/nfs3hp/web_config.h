#ifndef NFS3HP_WEB_CONFIG_H
#define NFS3HP_WEB_CONFIG_H
#include <lib/winapp.h>
namespace nfs3hp {
// Only the fingerprinted Modern menu commit sites call these functions.
bool isModernAudioDone(win32::WinApplication& app, x86::reg32 row);
void saveModernConfiguration(win32::WinApplication& app, x86::CPU& cpu,
    win32::MethodPtr writer, unsigned pc, const char* reason);
}
#endif
