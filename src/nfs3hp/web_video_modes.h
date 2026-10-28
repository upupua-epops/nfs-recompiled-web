#ifndef NFS3HP_WEB_VIDEO_MODES_H
#define NFS3HP_WEB_VIDEO_MODES_H
#include <lib/winapp.h>
namespace nfs3hp {
bool constrainWebVideoModes(win32::WinApplication& app, x86::reg32 about);
void installWebVideoModes(win32::WinApplication& app);
void reportModernVideoMode(win32::WinApplication& app,x86::reg32 width,x86::reg32 height);
void videoMenuEvent(win32::WinApplication& app,const x86::CPU& cpu,unsigned pc);
}
#endif
