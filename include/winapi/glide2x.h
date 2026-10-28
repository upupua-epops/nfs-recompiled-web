#ifndef glide2x_H_
#define glide2x_H_

#include <x86.h>
#include <winapi/types.h>
#include <lib/videolayout.h>

namespace win32
{

class WinApplication;
class Library;

}

namespace win32 { namespace glide2x
{

extern Library* s_glide2xRegistry;
// Private web extension, outside the original Glide2 enum set. No legacy alias.
inline constexpr x86::reg32 WebResolution1280x720 = 0x10000;
bool resolveVideoMode(x86::reg32 resolution,VideoLayout& layout);

}}

#endif
