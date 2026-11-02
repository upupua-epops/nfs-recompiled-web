#include "../experiments/modern-glide3/vertex_batch.h"
#include "../experiments/modern-glide3/race_graphics_config.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace driver_glide3;
int main(){
    VertexBatch b;std::array<GPUVertex,3> tri{};
    for(unsigned i=0;i<3;++i){tri[i].x=float(i);tri[i].q=float(i+1);tri[i].a=.5f;}
    assert(b.empty() && b.append(tri));tri[0].x=100;
    assert(b.data()[0].x==0); // owns the original values, not guest/stack pointers
    for(unsigned i=1;i<VertexBatch::Capacity/3;++i){tri[0].x=float(i);assert(b.append(tri));}
    assert(b.size()==VertexBatch::Capacity && !b.append(tri));
    for(unsigned i=1;i<VertexBatch::Capacity/3;++i)assert(b.data()[3*i].x==float(i));
    b.clear();assert(b.empty() && b.append(tri));
    auto c=RaceGraphicsConfig::read([](uint32_t){return 0u;},1280,720);
    assert(c.json().find("\"carDetail\":\"High\"")!=std::string::npos);
    assert(c.json().find("\"targetSize\":[1280,720]")!=std::string::npos);
    auto d=c;d.values[0]=2;assert(d!=c && d.json().find("\"carDetail\":\"Low\"")!=std::string::npos);
    d.values[0]=99;assert(d.json().find("\"carDetail\":\"Unknown\"")!=std::string::npos);
    d=c;d.width=640;assert(d!=c);
    std::puts("GLIDE3-VERTEX-BATCH-PASS: owned copies, primitive order, bounded capacity/reuse; config raw indices/labels/size/invalid values");
}
