#ifndef NFS3HP_WEB_VIDEO_MODES_H
#define NFS3HP_WEB_VIDEO_MODES_H
#include <lib/winapp.h>
namespace nfs3hp {
bool constrainWebVideoModes(win32::WinApplication& app, x86::reg32 about);
void installWebVideoModes(win32::WinApplication& app);
}
#endif
