// Link boundary only. No guest image mapping, DLL entry, THRASH call or Glide3
// implementation. This executable is NEVER staged or served as the game.
#include "modern_glide3_thrash.h"
#include <cstdio>
int main()
{
    // Retain the translated export registry and every source object at link.
    // Taking addresses does not execute any guest code.
    volatile auto registry = modern_glide3_thrash::s_registry;
    volatile auto entry = &modern_glide3_thrash::sub_1004342;
    volatile auto codeImage = modern_glide3_thrash::s__codeSegment;
    (void)registry;
    (void)entry;
    (void)codeImage;
    std::fputs("NON-OPERATIONAL Modern Glide3 translation link probe; no renderer\n", stderr);
    return 0;
}
