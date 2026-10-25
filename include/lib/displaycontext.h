#ifndef LIB_DISPLAYCONTEXT_H
#define LIB_DISPLAYCONTEXT_H
#include <lib/winapp.h>
namespace win32 {
// Browser desktop queries describe SDL's virtual display, not an OS desktop
// window or a drawable GDI surface. Each handle belongs to one application.
class DesktopWindow : public GenericResource {
public:
    explicit DesktopWindow(SDL_DisplayID display) : display(display) {}
    SDL_DisplayID display;
};
class DisplayContext : public GenericResource {
public:
    explicit DisplayContext(SDL_DisplayID display) : display(display) {}
    SDL_DisplayID display;
};
}
#endif
