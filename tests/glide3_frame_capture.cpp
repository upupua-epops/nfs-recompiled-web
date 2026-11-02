#include "../experiments/modern-glide3/frame_capture_packet.h"
#include <cassert>
#include <cstdio>
using namespace driver_glide3;
int main(){
 using namespace frame_capture;
 auto state=DrawState::opened(640,480);state.cull=2;state.depthMode=1;state.depthFunc=7;state.depthWrite=false;
 std::array<GPUVertex,3> vertices{};vertices[0].x=12;vertices[0].q=.000667f;
 assert(!recording());phase=4;assert(!recording());phase=2;reset();native(0x1003480);attempt(vertices,state,0x400,false);
 auto data=packet(vertices,state,0x400);assert(data.metadata[0]==0x4e465343 && data.metadata[2]==0x1003480 && data.metadata[3]==1 && data.metadata[4]==1);
 assert(data.vertices[0].x==12 && data.vertices[0].q==.000667f);
 attempt(vertices,state,0x400,true);assert(culled==1 && stored==1 && rejected[0].info[4]==2 && rejected[0].vertices[0].x==12);
 for(unsigned i=0;i<300;++i)attempt(vertices,state,0x400,true);assert(culled==301 && stored==256);
 phase=0;assert(!recording());
 std::puts("FRAME-CAPTURE-PACKET-PASS: exact padding ABI, unchanged vertex bytes, native quad grouping, CPU rejects and bounded storage");
}
