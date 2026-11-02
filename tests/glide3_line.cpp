#include "../experiments/modern-glide3/line_geometry.h"
#include <cassert>
#include <iostream>
using namespace driver_glide3;
int main(){
 GPUVertex a{16,32.5f,16384,1,1,0,0,.5f,0,0},b{144,32.5f,32768,.25f,0,0,1,1,64,0};
 auto s=lineStrip(a,b);assert(s[0].x==144 && s[0].y==32 && s[3].x==16 && s[3].y==33);
 assert(s[0].q==b.q && s[0].s==b.s && s[1].a==a.a && s[2].z==b.z);
 a.x=b.x=32.5f;a.y=144;b.y=16;s=lineStrip(a,b);assert(s[0].x==32 && s[1].x==32 && s[2].x==33 && s[0].y==144 && s[1].y==16);
 assert(std::abs(*referenceLineDepth(2,0,.8f,20)-.11111111f)<1e-6);
 assert(std::abs(*referenceLineDepth(2,0,.2f,20)-.44444445f)<1e-6);
 assert(*referenceLineDepth(2,0,65536,20)==1.f-1.f/65536);
 assert(!referenceLineDepth(2,0,3,20));
 assert(!referenceLineDepth(2,0,0,20));assert(!referenceLineDepth(2,0,1,3000));
 assert(*referenceLineDepth(1,32768,1,0)==.5f);
 std::cout<<"GLIDE3-LINE-CPU-PASS\n";
}
