#pragma once
#include "draw_contract.h"
namespace driver_glide3 {
// Applicable only inside one uninterrupted, owned GL lease. All other entries
// take the full path. Texture changes always initialize that object's sampler.
struct StateDelta {
    bool full,target,clip,depthMode,depthFunction,depthWrite,blend,dither,combine;
    bool alphaFunction,alphaReference,fogEnabled,fogTable,fogColor,fogLevel,texture,filter,clampS,clampT;
    static StateDelta between(bool valid,const DrawState& a,const DrawState& b,uint32_t oldTexture,uint32_t newTexture){
        const bool f=!valid,t=f || oldTexture!=newTexture;
        return {f,f || a.renderBuffer!=b.renderBuffer,f || a.clip!=b.clip,
            f || a.depthMode!=b.depthMode,f || a.depthFunc!=b.depthFunc,f || a.depthWrite!=b.depthWrite,
            f || a.blend!=b.blend,f || a.dither!=b.dither,f || a.colorCombine!=b.colorCombine || a.alphaCombine!=b.alphaCombine,
            f || a.alphaFunc!=b.alphaFunc,f || a.alphaRef!=b.alphaRef,
            f || a.fogData.mode!=b.fogData.mode || a.fogData.tableLoaded!=b.fogData.tableLoaded,
            f || a.fogData.table!=b.fogData.table,f || a.fogData.color!=b.fogData.color,f || a.fogData.level!=b.fogData.level,
            t,t || a.filter!=b.filter,t || a.clampS!=b.clampS,t || a.clampT!=b.clampT};
    }
};
}
