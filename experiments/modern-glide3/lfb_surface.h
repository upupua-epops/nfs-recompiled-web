#pragma once
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
#include "touch_preview_bridge.h"
#endif
#include <lib/winapp.h>
#include "webgl_device.h"
#include "draw_contract.h"
#include <memory>

namespace driver_glide3 {
struct LfbInfo {uint32_t size,pointer,pitch,format,origin;};
static_assert(sizeof(LfbInfo)==20 && offsetof(LfbInfo,pointer)==4 && offsetof(LfbInfo,pitch)==8);
class LfbSurface {
    struct Surface {
        std::unique_ptr<win32::MemMap> memory;
        std::vector<uint8_t> rgba;
        std::vector<uint16_t> packed;
        unsigned locks=0;
    };
    win32::WinApplication& app;WebGLDevice& device;
    std::array<Surface,2> buffers;
    std::array<int,2> locks{{-1,-1}};
    std::array<SDL_ThreadID,2> lockOwners{};
    uint32_t context;
    unsigned imageReports=0;
    bool sawNonblack=false;
public:
    LfbSurface(win32::WinApplication& app,WebGLDevice& device):app(app),device(device),context(device.token()) {}
    bool active() const {return locks[0]>=0 || locks[1]>=0;}
    static bool supported(uint32_t type,int buffer,int format,int origin,uint32_t pipeline) {
        return type<=1 && buffer>=0 && buffer<=1 && (format==0 || format==255) && origin==0 && pipeline==0;
    }
    bool lock(uint32_t type,int buffer,int format,int origin,uint32_t pipeline,uint32_t output) {
        if(!supported(type,buffer,format,origin,pipeline) || !device.onOwnerThread() || !context || context!=device.token() || locks[type]>=0 ||
            !output || !win32::MemMap::containsRange(output,20) || app.getMemory<uint32_t>(output)!=20)return false;
        auto& surface=buffers[buffer];
        SurfaceLayout layout;
        if(!SurfaceLayout::checked(device.width(),device.height(),layout))return false;
        if(!surface.locks) {
            auto memory=std::unique_ptr<win32::MemMap>(win32::MemMap::tryAllocate(layout.packedBytes));if(!memory)return false;
            std::vector<uint8_t> rgba;if(!device.readSurface(buffer,rgba))return false;
            if(rgba.size()!=layout.rgbaBytes)return false;
            surface.memory=std::move(memory);surface.rgba=std::move(rgba);surface.packed.resize(layout.packedBytes/2);
            auto* destination=reinterpret_cast<uint8_t*>(&app.getMemory<char>(surface.memory->getBlockStart()));
            for(size_t i=0;i<surface.packed.size();++i) {
                const auto* p=surface.rgba.data()+4*i;
                const uint16_t word=uint16_t((p[0]>>3)<<11)|uint16_t((p[1]>>2)<<5)|(p[2]>>3);
                surface.packed[i]=word;destination[2*i]=uint8_t(word);destination[2*i+1]=uint8_t(word>>8);
            }
        }
        const LfbInfo info{20,surface.memory->getBlockStart(),layout.pitch,0,0};
        app.getMemory<LfbInfo>(output)=info;surface.locks|=1u<<type;locks[type]=buffer;lockOwners[type]=SDL_GetCurrentThreadID();
        if(driver_glide3::diagnostics::verbose)std::fprintf(stderr,"[glide3-lfb-lock] type=%u buffer=%d requestedFormat=%d actual=RGB565 origin=upper-left pitch=%u guest=0x%x locks=0x%x GPU-read-complete=1\n",type,buffer,format,info.pitch,info.pointer,surface.locks);return true;
    }
    bool unlock(uint32_t type,int buffer) {
        if(type>1 || buffer<0 || buffer>1 || locks[type]!=buffer || lockOwners[type]!=SDL_GetCurrentThreadID() || !device.onOwnerThread() || context!=device.token())return false;
        auto& surface=buffers[buffer];size_t changed=0;
        if(type==1) {
            const bool trace=device.startupImageTrace && imageReports<8;
            uint32_t hash=2166136261u;size_t nonblack=0,firstChanged=surface.packed.size();
            auto candidate=surface.rgba;
            auto* source=reinterpret_cast<const uint8_t*>(&app.getMemory<char>(surface.memory->getBlockStart()));
            for(size_t i=0;i<surface.packed.size();++i) {
                const uint16_t word=uint16_t(source[2*i])|(uint16_t(source[2*i+1])<<8);
                if(trace)hash=((hash^source[2*i])*16777619u^source[2*i+1])*16777619u;
                if(device.startupImageTrace)nonblack+=word!=0;
                if(word==surface.packed[i])continue;
                if(firstChanged==surface.packed.size())firstChanged=i;
                const auto rgba=decode565(word);std::copy(rgba.begin(),rgba.end(),candidate.begin()+4*i);++changed;
            }
            if(changed && !device.writeSurface(buffer,candidate))return false;
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
            // The intro writes the front LFB directly. A successful front
            // upload already published it to the canvas without grBufferSwap.
            if (changed && buffer == 0) glide3_touch::introPublication();
#endif
            if(trace || (device.startupImageTrace && !sawNonblack && nonblack)) {
                if(!trace)for(size_t i=0;i<surface.packed.size()*2;++i)hash=(hash^source[i])*16777619u;
                ++imageReports;
                std::fprintf(stderr,"[startup-lfb-pixels] buffer=%d guest=0x%x size=%dx%d pitch=%d bytes=%zu hash=0x%08x nonblackWords=%zu changed=%zu firstChanged=%zu\n",buffer,surface.memory->getBlockStart(),device.width(),device.height(),device.width()*2,surface.packed.size()*2,hash,nonblack,changed,firstChanged);
                if(changed) {
                    const int x=int(firstChanged%device.width()),y=int(firstChanged/device.width());
                    GLint read=0,draw=0,viewport[4];glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);glGetIntegerv(GL_VIEWPORT,viewport);
                    const auto gpu=device.pixel(buffer,x,y),canvas=device.presentedPixel(x,y);
                    glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
                    glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
                    std::fprintf(stderr,"[startup-lfb-gpu] xy=%d,%d candidate=%u,%u,%u,%u GPU=%u,%u,%u,%u canvas=%u,%u,%u,%u error=0x%x\n",x,y,candidate[4*firstChanged],candidate[4*firstChanged+1],candidate[4*firstChanged+2],candidate[4*firstChanged+3],gpu[0],gpu[1],gpu[2],gpu[3],canvas[0],canvas[1],canvas[2],canvas[3],glGetError());
                }
                sawNonblack=sawNonblack || nonblack!=0;
            }
            surface.rgba=std::move(candidate);
            for(size_t i=0;i<surface.packed.size();++i)surface.packed[i]=uint16_t(source[2*i])|(uint16_t(source[2*i+1])<<8);
        }
        surface.locks&=~(1u<<type);locks[type]=-1;lockOwners[type]=0;
        if(driver_glide3::diagnostics::verbose)std::fprintf(stderr,"[glide3-lfb-unlock] type=%u buffer=%d changedPixels=%zu published=%u remaining=0x%x depthUntouched=1\n",type,buffer,changed,unsigned(type==1 && changed!=0),surface.locks);
        if(!surface.locks)surface=Surface{};
        return true;
    }
};
}
