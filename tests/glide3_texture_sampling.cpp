#include "../experiments/modern-glide3/texture_sampling.h"
#include <cassert>
#include <cstdio>
using namespace driver_glide3;
int main(){
 TextureSampling a,b;
 assert(a.changes(1,1,1,1).calls()==4);
 a.commit(1,1,1,1);assert(a.changes(1,1,1,1).calls()==0);
 assert(b.changes(1,1,1,1).calls()==4);b.commit(1,1,1,1);
 for(unsigned i=0;i<128;++i)assert((i%2?a:b).changes(1,1,1,1).calls()==0);
 assert(a.changes(1,0,1,1).calls()==2);a.commit(1,0,1,1);
 assert(a.changes(1,0,0,1).calls()==1);a.commit(1,0,0,1);
 assert(a.changes(1,0,0,0).calls()==1);
 assert(b.changes(1,1,1,1).calls()==0); // object A never changes B
 assert(a.changes(2,0,0,1).calls()==4); // owner/lease change
 a.invalidate();assert(a.changes(1,0,0,1).calls()==4);
 a={};assert(a.changes(1,1,1,1).calls()==4); // replacement/GL-name reuse
 assert(b.changes(0,1,1,1).calls()==4); // no proven epoch
 puts("TEXTURE-SAMPLING-PASS: independent objects, alternating binds, each parameter, epoch/owner retirement, invalidation/replacement; no GL");
}
