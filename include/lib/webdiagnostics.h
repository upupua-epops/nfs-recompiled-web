#ifndef LIB_WEBDIAGNOSTICS_H_
#define LIB_WEBDIAGNOSTICS_H_

#ifdef __EMSCRIPTEN__
#include <x86.h>

namespace win32
{
void reportWebMessageBox(const char* caption, const char* text, unsigned int type,
                         const x86::CPU& cpu);
void traceWebGraphics(const char* operation, const void* window, const void* context,
                      bool success, const char* error = nullptr);
void traceWebCanvas(const char* stage);
}
#endif

#endif
