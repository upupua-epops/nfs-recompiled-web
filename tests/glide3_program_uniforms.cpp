#include "../experiments/modern-glide3/program_uniforms.h"
#include <cassert>
#include <cstdio>
using namespace driver_glide3;
int main(){
    ProgramUniforms cache;unsigned queries=0;
    assert(!cache.matches(1,10) && cache[ProgramUniforms::Viewport]==-1);
    assert(cache.link(1,10,[&](const char*){return int(queries++);}));
    assert(queries==ProgramUniforms::Count && cache.matches(1,10) && !cache.matches(2,10) && !cache.matches(1,11));
    assert(cache[ProgramUniforms::Viewport]==0 && cache[ProgramUniforms::Texture]==ProgramUniforms::Count-1);
    // Same program name/context can be relinked: locations MUST be resolved anew.
    assert(cache.link(1,10,[&](const char*){return int(queries++);}));
    assert(queries==2*ProgramUniforms::Count && cache[ProgramUniforms::Viewport]==ProgramUniforms::Count);
    unsigned partial=0;
    assert(!cache.link(1,10,[&](const char*){return ++partial==4?-1:23;}));
    assert(!cache.matches(1,10));
    for(unsigned i=0;i<ProgramUniforms::Count;++i)assert(cache[ProgramUniforms::Slot(i)]==-1);
    assert(!cache.link(0,10,[](const char*){assert(false);return 0;}));
    assert(!cache.link(1,0,[](const char*){assert(false);return 0;}));
    assert(cache.link(1,11,[](const char*){return 42;}));
    cache.invalidate();assert(!cache.matches(1,11));
    std::puts("GLIDE3-PROGRAM-UNIFORMS-PASS: link, location0, relink, context identity, failed partial lookup and retirement");
}
