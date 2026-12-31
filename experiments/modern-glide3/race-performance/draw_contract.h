#pragma once
#include <array>
#include <algorithm>
#include <cstddef>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>
#include "precision_contract.h"
#include "texture_arena.h"
#include <lib/glidefog.h>

namespace driver_glide3 {
struct TexInfo {int32_t small,large,aspect,format;uint32_t data;};
static_assert(sizeof(TexInfo)==20 && offsetof(TexInfo,data)==16);
struct DriverVertex {float x,y,z,q;uint32_t argb,unusedColor;float s,t;};
static_assert(sizeof(DriverVertex)==32 && offsetof(DriverVertex,argb)==16 && offsetof(DriverVertex,s)==24);
struct GPUVertex {float x,y,z,q,r,g,b,a,s,t;};

struct DrawState {
private:
    std::array<std::optional<int32_t>,5> offsets;
    uint32_t vertexExtent=0;

    uint32_t validateVertexExtent() const {
        uint32_t result=0;constexpr uint32_t sizes[]={8,4,4,4,8};
        for(unsigned i=0;i<5;++i) {if(!offsets[i])return 0;result=std::max(result,uint32_t(*offsets[i])+sizes[i]);}
        for(unsigned i=0;i<5;++i)for(unsigned j=i+1;j<5;++j)
            if(*offsets[i]<*offsets[j]+int32_t(sizes[j]) && *offsets[j]<*offsets[i]+int32_t(sizes[i]))return 0;
        return result;
    }

public:
    // No invented initialization defaults: require the relevant setters before
    // drawing. Disabled features are explicit states, not silently ignored calls.
    std::optional<int32_t> coordinate,renderBuffer,colorCombine,alphaCombine;
    std::optional<int32_t> filter,clampS,clampT,mipmap,depthMode,depthFunc,cull,alphaFunc,alphaRef;
    std::optional<int32_t> fog,chroma,dither,bias;
    std::optional<std::array<uint32_t,4>> clip,blend;
    std::optional<bool> depthWrite,mipmapDither;
    std::optional<float> lodBias;
    std::optional<uint32_t> chromaValue;
    // Native table/color/mode plus the confirmed port level captured at submission.
    win32::GlideFog fogData;
    std::optional<std::array<float,3>> gamma;
    std::optional<bool> orderedAA;
    bool texCombine=false;
    uint64_t revision=0;
    // All state consumed by GL submission, excluding revision counters and
    // guest vertex layout (vertices are converted before GL). Compare values,
    // not only revision: repeated valid setters must not force GL round trips.
    bool sameGPUState(const DrawState& b) const {
        return renderBuffer==b.renderBuffer && colorCombine==b.colorCombine && alphaCombine==b.alphaCombine &&
            filter==b.filter && clampS==b.clampS && clampT==b.clampT && depthMode==b.depthMode &&
            depthFunc==b.depthFunc && depthWrite==b.depthWrite && clip==b.clip && blend==b.blend &&
            dither==b.dither && alphaFunc==b.alphaFunc && alphaRef==b.alphaRef &&
            fogData.mode==b.fogData.mode && fogData.tableLoaded==b.fogData.tableLoaded &&
            fogData.color==b.fogData.color && fogData.table==b.fogData.table && fogData.level==b.fogData.level;
    }
    static int parameterIndex(uint32_t parameter) {
        switch(parameter) {case 1:return 0;case 2:return 1;case 4:return 2;case 0x30:return 3;case 0x40:return 4;default:return -1;}
    }
    bool layout(uint32_t parameter,uint32_t offset,uint32_t enabled) {
        const int index=parameterIndex(parameter);
        if(index<0 || enabled>1 || offset%4 || offset>224)return false;
        offsets[index]=enabled?std::optional<int32_t>(int32_t(offset)):std::nullopt;
        vertexExtent=validateVertexExtent();
        ++revision;
        return true;
    }
    uint32_t vertexBytes() const {return vertexExtent;}
    bool canonicalWindowLayout() const {
        return vertexExtent==sizeof(DriverVertex) && offsets[0]==0 && offsets[1]==8 && offsets[2]==12 &&
            offsets[3]==16 && offsets[4]==24;
    }
    bool set(const std::string& name,const std::vector<uint32_t>& p) {
        auto scalar=[&](std::optional<int32_t>& field,int maximum) {if(p.size()!=1 || p[0]>uint32_t(maximum))return false;field=int32_t(p[0]);return true;};
        bool accepted=false;
        if(name=="grCoordinateSpace")accepted=scalar(coordinate,0); // window coordinates only
        else if(name=="grRenderBuffer")accepted=scalar(renderBuffer,1);
        else if(name=="grTexCombine") {accepted=p==std::vector<uint32_t>({0,1,0,1,0,0,0});if(accepted)texCombine=true;}
        else if(name=="grColorCombine" || name=="grAlphaCombine") {
            const bool local=p==std::vector<uint32_t>({1,0,0,2,0});
            const bool textured=p==std::vector<uint32_t>({3,1,0,1,0});
            accepted=local || textured;if(accepted)(name=="grColorCombine"?colorCombine:alphaCombine)=textured?1:0;
        }
        else if(name=="grTexFilterMode") {accepted=p.size()==3 && p[0]==0 && p[1]<=1 && p[1]==p[2];if(accepted)filter=int32_t(p[1]);}
        else if(name=="grTexClampMode") {accepted=p.size()==3 && p[0]==0 && p[1]<=1 && p[2]<=1;if(accepted){clampS=int32_t(p[1]);clampT=int32_t(p[2]);}}
        else if(name=="grTexMipMapMode") {
            // Only single-level sources can be bound. DISABLE and NEAREST
            // therefore select exactly that level; no chain/trilinear claim.
            accepted=p.size()==3 && p[0]==0 && p[1]<=1 && p[2]==0;if(accepted)mipmap=int32_t(p[1]);
        }
        else if(name=="grTexLodBiasValue") {accepted=p.size()==2 && p[0]==0 && (p[1]&0x7fffffff)==0;if(accepted)lodBias=0;}
        else if(name=="grDepthBufferMode")accepted=scalar(depthMode,2); // distinct reference W mapping
        else if(name=="grDepthBufferFunction")accepted=scalar(depthFunc,7);
        else if(name=="grDepthMask") {accepted=p.size()==1 && p[0]<=1;if(accepted)depthWrite=bool(p[0]);}
        else if(name=="grCullMode")accepted=scalar(cull,2);
        else if(name=="grAlphaTestFunction")accepted=scalar(alphaFunc,7);
        else if(name=="grAlphaTestReferenceValue")accepted=scalar(alphaRef,255);
        else if(name=="grFogMode") {accepted=p.size()==1 && win32::GlideFog::supportedMode(p[0]);if(accepted){fog=int32_t(p[0]);fogData.mode=p[0];}}
        else if(name=="grFogColorValue") {accepted=p.size()==1;if(accepted)fogData.color=p[0];}
        else if(name=="guGammaCorrectionRGB") {accepted=p==std::vector<uint32_t>({0x3f800000,0x3f800000,0x3f800000});if(accepted)gamma=std::array<float,3>{1,1,1};}
        else if(name=="grChromakeyMode")accepted=scalar(chroma,0);
        else if(name=="grChromakeyValue") {accepted=p.size()==1;if(accepted)chromaValue=p[0]&0x00ffffff;}
        else if(name=="grDitherMode") {accepted=p.size()==1 && bool(ditherEnabled(int32_t(p[0])));if(accepted)dither=int32_t(p[0]);}
        else if(name=="grDepthBiasLevel")accepted=scalar(bias,0);
        else if(name=="grEnable" || name=="grDisable") {
            accepted=p==std::vector<uint32_t>({2});if(accepted)mipmapDither=name=="grEnable";
            if(name=="grDisable" && p==std::vector<uint32_t>({1})) {orderedAA=false;accepted=true;}
        }
        else if(name=="grClipWindow") {accepted=p.size()==4 && p[0]<=p[2] && p[1]<=p[3];if(accepted)clip=std::array<uint32_t,4>{p[0],p[1],p[2],p[3]};}
        else if(name=="grAlphaBlendFunction") {
            accepted=p.size()==4;
            for(auto factor:p)accepted=accepted && (factor==0 || factor==1 || factor==4 || factor==5);
            if(accepted)blend=std::array<uint32_t,4>{p[0],p[1],p[2],p[3]};
        }
        if(accepted)++revision;return accepted;
    }
    static DrawState opened(int width,int height) {
        DrawState s;
        // Established Glide opening defaults (gsst.c assertDefaultState and
        // clearBuffers). Unrepresented default combiners remain UNSET until
        // the controller supplies a supported combination.
        s.coordinate=0;s.renderBuffer=1;s.clip=std::array<uint32_t,4>{0,0,uint32_t(width),uint32_t(height)};
        s.blend=std::array<uint32_t,4>{4,0,4,0};s.alphaFunc=7;s.alphaRef=0;
        s.depthMode=0;s.depthFunc=1;s.depthWrite=false;s.bias=0;s.cull=0;
        s.dither=2;s.fog=0;s.chroma=0;s.filter=0;s.clampS=1;s.clampT=1;s.mipmap=0;
        s.mipmapDither=false;s.orderedAA=false;s.lodBias=0;s.gamma=std::array<float,3>{1,1,1};return s;
    }
    bool ready() const {
        return vertexBytes() && coordinate && renderBuffer && colorCombine && alphaCombine && texCombine &&
            filter && clampS && clampT && mipmap && depthMode && depthFunc && depthWrite && cull &&
            alphaFunc && (alphaFunc==7 || alphaRef) && fog && chroma && dither && bias && clip && blend;
    }
    std::optional<GPUVertex> decode(const uint8_t* bytes) const {
        if(!vertexBytes())return {};
        auto number=[&](unsigned index,unsigned delta=0) {float value;std::memcpy(&value,bytes+*offsets[index]+delta,4);return value;};
        uint32_t color;std::memcpy(&color,bytes+*offsets[3],4);
        GPUVertex out{number(0),number(0,4),number(1),number(2),float((color>>16)&255)/255,float((color>>8)&255)/255,float(color&255)/255,float(color>>24)/255,number(4),number(4,4)};
        if(!std::isfinite(out.x) || !std::isfinite(out.y) || !std::isfinite(out.z) || !std::isfinite(out.q) ||
            !std::isfinite(out.s) || !std::isfinite(out.t) || out.q<=0 || out.z<0 || out.z>65535)return {};
        return out;
    }
};
inline std::array<uint8_t,4> decode565(uint16_t value) {
    const uint8_t r=(value>>11)&31,g=(value>>5)&63,b=value&31;
    return {uint8_t((r<<3)|(r>>2)),uint8_t((g<<2)|(g>>4)),uint8_t((b<<3)|(b>>2)),255};
}
// Guest little-endian A1:R5:G5:B5 -> GL R5:G5:B5:A1. No premultiplication
// or loss of hidden RGB in transparent texels. Upload as RGB5_A1, not RGBA8.
inline uint16_t argb1555ToRGBA5551(uint16_t value) {
    return uint16_t(((value&0x7fff)<<1)|(value>>15));
}
// A4:R4:G4:B4 -> GL R4:G4:B4:A4, exact nibble permutation. Four-bit
// normalized channels are n/15 (equivalently n*17 in RGBA8 readback).
inline uint16_t argb4444ToRGBA4444(uint16_t value) {
    return uint16_t(((value&0x0fff)<<4)|(value>>12));
}
inline bool supportedTextureFormat(int format) {return format==10 || format==11 || format==12;}
inline const char* textureUploadShapeError(int tmu,int lod,int large,int aspect,int format,uint32_t mask,int first,int last) {
    if(tmu!=0)return "unsupported TMU (requires TMU0)";
    if(lod<0 || lod>TextureArena::MaxLod || large<0 || large>TextureArena::MaxLod)
        return "LOD outside implemented range0..9";
    if(lod!=large)return "mip chains not implemented (requires one level)";
    if(aspect!=0)return "rectangular texture aspect not implemented";
    if(!supportedTextureFormat(format))return "texture format not implemented";
    if(mask!=3)return "split odd/even mip masks not implemented";
    if(first!=0 || last!=(1<<lod)-1)return "partial row update not implemented";
    return nullptr;
}
}
