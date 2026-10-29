#ifndef NFS3HP_WEB_FOG_MENU_H
#define NFS3HP_WEB_FOG_MENU_H
#include <lib/winapp.h>
namespace nfs3hp {
void installWebFogMenu(win32::WinApplication& app);
// True only after an outermost Done, when the existing config writer is needed.
bool fogMenuEvent(win32::WinApplication&,const x86::CPU&,unsigned pc);
bool resolveWebFogText(win32::WinApplication&,x86::CPU&);
}
#endif
