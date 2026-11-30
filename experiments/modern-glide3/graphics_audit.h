#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <sstream>
#include <algorithm>
#include "texture_arena.h"

namespace driver_glide3::graphics_audit {
// Only the existing VM owner writes Bank. Browser requests are atomic; browser
// publication uses RaceSnapshot elsewhere, never this mutable bank directly.
inline std::atomic<bool> requested{false};
inline bool enabled=false;
inline constexpr unsigned Categories=8, StatesPerCategory=3, StateLimit=Categories*StatesPerCategory, TextureLimit=12, SamplePeriod=128;
inline constexpr const char* Fields="context,sourceTMU,glObject,format,width,height,largeLodLog2,smallLodLog2,textureAlphaMin,textureAlphaMax,targetBuffer,targetWidth,targetHeight,clipX0,clipY0,clipX1,clipY1,depthMode,depthFunction,depthWrite,cull,colorCombine,alphaCombine,alphaFunction,alphaReference,blendSrcRGB,blendDstRGB,blendSrcAlpha,blendDstAlpha,dither,filter,clampS,clampT,mipmap,lodBiasFloatBits,fogMode,fogTableLoaded,fogLevel,fogColor,fogTableHash";
using Key=std::array<uint32_t,40>;
struct Tag {unsigned reason=1;uint64_t configuration=0,session=0;
    bool operator!=(const Tag& b)const{return reason!=b.reason || configuration!=b.configuration || session!=b.session;}};
struct State {unsigned category=0;uint64_t draw=0,vertices=0,epoch=0;Key key{};};
struct Texture {uint32_t context=0,source=0,object=0,edge=0,format=0,lod=0,alphaMin=0,alphaMax=0;uint64_t epoch=0;};
struct Bank {
    Tag first{},last{};bool mixed=false;
    uint64_t drawSerial=0,resourceEpoch=0,uploads=0,uploadFailures=0,bindFailures=0,retired=0;
    std::array<uint64_t,Categories> draws{},vertices{},samples{};
    std::array<State,StateLimit> states{};unsigned usedStates=0;uint64_t omittedStates=0;
    std::array<unsigned,Categories> stateCount{},replaceCursor{};
    std::array<std::array<uint64_t,TextureArena::MaxLod+1>,3> uploadShapes{};
    std::array<Texture,TextureLimit> textures{};unsigned usedTextures=0;uint64_t omittedTextures=0;
    void tag(Tag t){if(t!=last)mixed=true;last=t;}
    void resetWindow(){const auto serial=drawSerial,epoch=resourceEpoch;const auto t=last;*this=Bank{};drawSerial=serial;resourceEpoch=epoch;first=last=t;}
    bool select(unsigned category,unsigned count){
        category=std::min(category,Categories-1);const auto n=draws[category]++;
        vertices[category]+=count;++drawSerial;
        // First draw per category/window, then every128. No clock, GL query,
        // synchronization, guest read, allocation or per-draw log here.
        if(n && (n&(SamplePeriod-1)))return false;
        ++samples[category];return true;
    }
    void state(unsigned category,unsigned count,const Key& key){
        category=std::min(category,Categories-1);
        // Deduplicate only diagnostic records, never renderer state or draws.
        const unsigned base=category*StatesPerCategory;
        for(unsigned i=0;i<stateCount[category];++i)if(states[base+i].key==key)return;
        unsigned slot;
        if(stateCount[category]<StatesPerCategory){slot=stateCount[category]++;++usedStates;}
        else {slot=replaceCursor[category]++%StatesPerCategory;++omittedStates;}
        states[base+slot]={category,drawSerial,count,resourceEpoch,key};
    }
    void upload(uint32_t context,uint32_t source,uint32_t object,unsigned edge,unsigned format,unsigned lod,unsigned lo,unsigned hi){
        ++uploads;++resourceEpoch;
        if(format>=10 && format<=12 && lod<=TextureArena::MaxLod)++uploadShapes[format-10][lod];
        if(usedTextures==textures.size()){++omittedTextures;return;}
        textures[usedTextures++]={context,source,object,edge,format,lod,lo,hi,resourceEpoch};
    }
    std::string json()const{
        std::ostringstream o;o<<"{\"schema\":1,\"samplePeriod\":"<<SamplePeriod
         <<",\"selection\":\"first per category/window then every128 actual GL submissions; not a statistical material inventory\",\"tagStart\":["<<first.reason<<','<<first.configuration<<','<<first.session
         <<"],\"tagEnd\":["<<last.reason<<','<<last.configuration<<','<<last.session<<"],\"mixedTags\":"<<(mixed?"true":"false")
         <<",\"globalDrawSerial\":"<<drawSerial<<",\"resourceEpoch\":"<<resourceEpoch<<",\"workColumns\":[\"draws\",\"vertices\",\"selectedStateSamples\"],\"work\":[";
        for(unsigned i=0;i<Categories;++i){if(i)o<<',';o<<'['<<draws[i]<<','<<vertices[i]<<','<<samples[i]<<']';}
        o<<"],\"stateFields\":\""<<Fields<<"\",\"stateRows\":[";
        bool firstState=true;
        for(unsigned c=0;c<Categories;++c)for(unsigned i=0;i<stateCount[c];++i){if(!firstState)o<<',';firstState=false;const auto& s=states[c*StatesPerCategory+i];o<<"{\"category\":"<<s.category<<",\"drawSerial\":"<<s.draw<<",\"vertices\":"<<s.vertices<<",\"resourceEpoch\":"<<s.epoch<<",\"values\":[";
            for(unsigned j=0;j<s.key.size();++j){if(j)o<<',';o<<s.key[j];}o<<"]}";}
        o<<"],\"omittedStateVariants\":"<<omittedStates<<",\"uploads\":"<<uploads<<",\"uploadFailures\":"<<uploadFailures<<",\"bindFailures\":"<<bindFailures<<",\"retiredTextures\":"<<retired
         <<",\"textureEventFields\":\"context,sourceTMU,glObject,width,height,format,largeLodLog2,smallLodLog2,alphaMin,alphaMax,globalResourceEpoch\",\"textureEvents\":[";
        for(unsigned i=0;i<usedTextures;++i){if(i)o<<',';const auto& t=textures[i];o<<'['<<t.context<<','<<t.source<<','<<t.object<<','<<t.edge<<','<<t.edge<<','<<t.format<<','<<t.lod<<','<<t.lod<<','<<t.alphaMin<<','<<t.alphaMax<<','<<t.epoch<<']';}
        o<<"],\"uploadShapeFields\":\"format,edge,count; includes events omitted from detailed list\",\"uploadShapes\":[";
        bool first=true;for(unsigned f=0;f<3;++f)for(unsigned l=0;l<=TextureArena::MaxLod;++l)if(uploadShapes[f][l]){if(!first)o<<',';first=false;o<<'['<<f+10<<','<<(1u<<l)<<','<<uploadShapes[f][l]<<']';}
        o<<"],\"omittedTextureEvents\":"<<omittedTextures<<",\"stateRetention\":\"three rotating sampled representatives per category; CPU cull unknown at batch granularity; mip setter recorded at GPU-state establishment\",\"mipContract\":\"one supplied resident level, no generated chain\",\"identityLimits\":\"TMU/GL identifiers are not asset names, car IDs or LOD model IDs; resourceEpoch is global, not per-texture generation\"}";
        return o.str();
    }
};
inline Bank bank;
inline bool applyRequest(){const bool next=requested.load(std::memory_order_relaxed);if(next==enabled)return false;enabled=next;bank.resetWindow();return true;}
}
