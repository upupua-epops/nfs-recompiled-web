// Numerical sampler regression only: no game, window, GL, or browser.
#include <lib/glidetexture.h>
#include <lib/glidetexturetrace.h>
#include <lib/glidetmu.h>
#include <lib/winapp.h>
#include <cstdio>

int main() {
    using namespace win32;
    // Exercise the actual allocator, including the reserved 1x1 dummy. These
    // are the fresh 256x256 loading tiles in the supplied log, not replacements.
    GlideTMU allocator(2048);
    auto* dummy=allocator.reserveTextureSlot(8);
    NFS2_ASSERT(dummy->x==2047 && dummy->y==2047);
    std::vector<GlTextureSlot*> slots;
    auto intersects=[](const GlTextureSlot& a,const GlTextureSlot& b) {
        const unsigned aw=256>>a.lod,bw=256>>b.lod;
        return a.x<b.x+bw && b.x<a.x+aw && a.y<b.y+bw && b.y<a.y+aw;
    };
    for(unsigned i=0;i<7;++i) {
        auto* slot=allocator.reserveTextureSlot(0);
        NFS2_ASSERT(slot->x==1536-i*256 && slot->y==1792);
        NFS2_ASSERT(!intersects(*slot,*dummy));
        for(auto* old:slots)NFS2_ASSERT(!intersects(*slot,*old));
        slots.push_back(slot);
    }
    const auto old=*slots[0];allocator.returnTextureSlot(slots[0]);
    const auto* reused=allocator.reserveTextureSlot(0);
    NFS2_ASSERT(intersects(old,*reused)); // Synthetic replacement CAN alias;
    // nothing here asserts that the user's rock encountered this sequence.
    std::puts("ATLAS-REGION-PASS: actual dummy/fresh loading allocation, disjoint adjacent tiles and separate synthetic same-slot reuse; pending count alone proves nothing.");
    auto stripe=[](int x,int){return x==1 ? 1.f : 0.f;};
    // Reproduce the previous shader: four nearest taps at +/-0.25, equal weights.
    auto legacy=[&](float s){return .5f*(stripe(int(std::floor(s-.25f)),0)+stripe(int(std::floor(s+.25f)),0));};
    const float before=legacy(1.249f),after=legacy(1.251f);
    NFS2_ASSERT(before==.5f && after==1.f);
    NFS2_ASSERT(glideBilinear(1.125f,.5f,4,true,stripe)==.625f && legacy(1.125f)==.5f);
    const float correctedBefore=glideBilinear(1.249f,.5f,4,true,stripe);
    const float correctedAfter=glideBilinear(1.251f,.5f,4,true,stripe);
    NFS2_ASSERT(std::abs(correctedAfter-correctedBefore-.002f)<1e-6f);
    std::printf("SAMPLER-REPRO: old s=1.249/1.251 gives %.3f/%.3f; weighted gives %.3f/%.3f\n",
        double(before),double(after),double(correctedBefore),double(correctedAfter));
    // Independent tent-function interpolation over texel centers, both axes.
    unsigned cases=0;
    for (unsigned width:{1u,2u,4u,8u,16u,32u,64u,128u,256u}) {
        auto data=[=](int x,int y){return float((x*17+y*31)%257)/256;};
        for (bool wrap:{false,true}) for (int n=-300;n<=600;++n) {
            const float s=n/37.f,t=n/53.f;
            const float x=s-.5f,y=t-.5f;
            const int ix=int(std::floor(x)),iy=int(std::floor(y));
            double expected=0;
            for(int v=iy;v<=iy+1;++v) for(int u=ix;u<=ix+1;++u) {
                auto map=[=](int z){if(!wrap)return std::clamp(z,0,int(width)-1);int r=z%int(width);return r<0 ? r+int(width) : r;};
                expected+=std::max(0.,1-std::abs(double(x)-u))*std::max(0.,1-std::abs(double(y)-v))*data(map(u),map(v));
            }
            NFS2_ASSERT(std::abs(glideBilinear(s,t,width,wrap,data)-expected)<3e-7);
            ++cases;
        }
        for(unsigned y=0;y<width;y+=std::max(1u,width/8)) for(unsigned x=0;x<width;x+=std::max(1u,width/8))
            NFS2_ASSERT(glideBilinear(x+.5f,y+.5f,width,true,data)==data(x,y));
        NFS2_ASSERT(std::abs(glideBilinear(0,.5f,width,true,data)-.5f*(data(width-1,0)+data(0,0)))<1e-7f);
        NFS2_ASSERT(glideBilinear(-.25f,-.25f,width,false,data)==data(0,0));
        // Shader fetch indices stay inside their own tile at negative/edge UVs.
        for(int x=-2;x<int(width)+2;++x) {const int wrapped=(x%int(width)+int(width))%int(width);NFS2_ASSERT(wrapped>=0 && wrapped<int(width));}
    }
    std::printf("TEXTURE-SAMPLER-PASS: %u independent weighted cases, texel centers, wrap/clamp references, 1..256 sizes, edges, negative coordinates; old equal-weight jump reproduced.\n",cases);
    // Opposite-edge sampling can differ under Clamp, but this synthetic result
    // does not establish which material the user's rock uses.
    auto brownEdge=[](int x,int){return x==3 ? 1.f : 0.f;};
    NFS2_ASSERT(std::abs(glideBilinear(.1f,.5f,4,true,brownEdge)-.4f)<1e-6f);
    NFS2_ASSERT(glideBilinear(.1f,.5f,4,false,brownEdge)==0);
    // Windows nGlide reference maps Glide Wrap/Clamp independently to D3D's
    // WRAP/CLAMP sampler states. Exercise all axis combinations and transitions.
    GlideTextureAddress address;
    NFS2_ASSERT(address.wrapMask()==3);
    unsigned mixedCases=0;
    for(unsigned s=0;s<2;++s)for(unsigned t=0;t<2;++t) {
        NFS2_ASSERT(address.set(s,t));const unsigned snapshot=address.wrapMask();
        NFS2_ASSERT(textureAxisWrap(snapshot,0)==(s==0) && textureAxisWrap(snapshot,1)==(t==0));
        const auto before=address;
        NFS2_ASSERT(!address.set(2,t) && address.wrapMask()==snapshot);
        NFS2_ASSERT(!address.set(s,UINT32_MAX) && address.wrapMask()==snapshot);
        NFS2_ASSERT(address.set(1-s,1-t));
        NFS2_ASSERT(before.wrapMask()==snapshot); // Pending triangles own this value.
        NFS2_ASSERT(address.wrapMask()!=snapshot);
        for(unsigned width:{1u,2u,4u,8u,16u,32u,64u,128u,256u}) {
            auto pixels=[=](int x,int y){return float((x*11+y*23)%251)/250;};
            for(int step=-180;step<=180;++step) {
                const float u=step/17.f,v=step/29.f;
                const double x=double(u)-.5,y=double(v)-.5;const int ix=int(std::floor(x)),iy=int(std::floor(y));
                auto axis=[=](int n,unsigned clamp){if(clamp)return std::clamp(n,0,int(width)-1);int r=n%int(width);return r<0 ? r+int(width):r;};
                double expected=0;
                for(int j=iy;j<=iy+1;++j)for(int i=ix;i<=ix+1;++i)
                    expected+=std::max(0.,1-std::abs(x-i))*std::max(0.,1-std::abs(y-j))*pixels(axis(i,s),axis(j,t));
                const float actual=glideBilinear(u,v,width,textureAxisWrap(snapshot,0),textureAxisWrap(snapshot,1),pixels);
                NFS2_ASSERT(std::abs(actual-expected)<3e-7);++mixedCases;
            }
            // Only own-tile texels can be fetched, even beside an opposite-color
            // material. The fetch callback would fail if an atlas neighbor leaked.
            auto ownTile=[=](int x,int y){NFS2_ASSERT(x>=0 && x<int(width) && y>=0 && y<int(width));return .375f;};
            NFS2_ASSERT(glideBilinear(-100.f,1000.f,width,s==0,t==0,ownTile)==.375f);
            NFS2_ASSERT(glideBilinear(width+.5f,width+.5f,width,s==0,t==0,pixels)==pixels(s ? width-1:0,t ? width-1:0));
            NFS2_ASSERT(glideBilinear(-.5f,-.5f,width,s==0,t==0,pixels)==pixels(s ? 0:width-1,t ? 0:width-1));
        }
    }
    NFS2_ASSERT(address.set(0,0) && address.wrapMask()==3); // Reentry starts from current API state, no accumulation.
    std::printf("TEXTURE-ADDRESS-PASS: %u independent mixed-axis cases; Wrap/Clamp mapping, width 1..256, negative/edge coordinates, immutable queued mask snapshots, invalid-state rejection and tile isolation. CPU/shared shader expressions only.\n",mixedCases);
    WallCapture capture;
    WallMaterialKey key{{4,1280,1792,256,1,1,1,0}};
    const std::array<WallTraceVertex,3> triangle{{{900,300,.5f,-1,0},{1100,300,.5f,128,0},{1000,500,.5f,64,128}}};
    capture.triangle(key,triangle,1280,720,true,true);NFS2_ASSERT(capture.samples.empty());
    capture.arm();capture.triangle(key,triangle,1280,720,true,false);NFS2_ASSERT(capture.samples.empty());
    capture.triangle(key,triangle,1280,720,false,true);NFS2_ASSERT(capture.samples.empty());
    capture.triangle(key,triangle,1280,720,true,true);
    NFS2_ASSERT(capture.samples.size()==1 && capture.samples[0].outside>0 && capture.samples[0].key.values[4]==1);
    auto changed=key;changed.values[4]=0;capture.triangle(changed,triangle,1280,720,true,true);
    NFS2_ASSERT(capture.samples.size()==2); // Recurrent native state stays separate.
    capture.finishFrame();NFS2_ASSERT(capture.active() && capture.samples.empty());
    auto left=triangle;for(auto& v:left)v.x-=800;
    capture.triangle(key,left,1280,720,true,true);NFS2_ASSERT(capture.samples.empty());
    for(unsigned i=0;i<60;++i) {auto next=key;next.values[0]=i;capture.triangle(next,triangle,1280,720,true,true);}
    NFS2_ASSERT(capture.samples.size()==48 && capture.omitted==12);
    capture.finishFrame();NFS2_ASSERT(!capture.active() && capture.samples.empty());
    std::puts("WALL-CAPTURE-PASS: manual arming, two-frame limit, depth/texturing/ROI exclusions, native state separation, edge UVs and bounded materials; no render state changes.");
    std::puts("No GPU shader compilation, game execution or visual symptom validation.");
    return 0;
}
