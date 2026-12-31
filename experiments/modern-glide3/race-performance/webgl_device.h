#include "final_profile.h"
#pragma once
#include "open_contract.h"
#include <emscripten/html5.h>
#include <emscripten/threading.h>
#include <GLES3/gl3.h>
#include "gl_diagnostics.h"
#include <cstdio>
#include <array>
#include <SDL3/SDL.h>
#include <memory>
#include <vector>
#include <cstring>

EM_JS(int, glide3_probe_attributes, (), {
    const canvas=document.querySelector('#glide3-canvas');
    const gl=canvas && canvas.getContext('webgl2');
    if(!gl || !(gl instanceof WebGL2RenderingContext) || gl.isContextLost())return 0;
    const attributes=gl.getContextAttributes();
    if(!attributes || typeof attributes.depth!=='boolean' || typeof attributes.antialias!=='boolean')return 0;
    console.log('[webgl-standard-attributes]',JSON.stringify(attributes));
    return 1|(attributes.depth?2:0)|(attributes.antialias?4:0);
});

namespace driver_glide3 {
// This isolated executable runs main and the translated CPU synchronously on
// the browser main runtime thread. No canvas transfer, offscreen proxy or Glide2
// renderer state. Pthread callers are rejected instead of touching a foreign GL.
class WebGLDevice {
    EMSCRIPTEN_WEBGL_CONTEXT_HANDLE m_context=0;
    std::array<GLuint,2> m_fbo{},m_color{};
    GLuint m_depth=0;
    int m_width=0,m_height=0;
    OpenState m_open;
    bool m_verified=false;
    ModeMask m_availableModes=0;
    bool m_testCleanup=false;
    SDL_ThreadID m_owner=0;
    SDL_ThreadID m_lastLease=0;
    unsigned m_leaseReports=0;
    mutable unsigned m_imageReports=0;
    SDL_Window* m_sdlWindow=nullptr;
    std::shared_ptr<void> m_sharedContext;
    uint32_t m_window=0x2001d;
    std::array<std::array<uint32_t,4>,16> m_reportedClips{};
    unsigned m_clipReports=0;
#ifdef GLIDE3_FRAME_CAPTURE_TEST
    bool m_failNextOpen=false;
#endif
    static EM_BOOL lost(int,const void*,void* self) {
        auto& device=*static_cast<WebGLDevice*>(self);
        device.m_open.lose();device.m_verified=false;
        std::fputs("[webgl-context] LOST: tokens invalidated; recovery NOT implemented\n",stderr);
        // Do not preventDefault: automatic restoration is not supported here.
        return EM_FALSE;
    }
    static EM_BOOL restored(int,const void*,void*) {
        std::fputs("[webgl-context] restored event; provider remains unavailable, reload probe\n",stderr);return EM_FALSE;
    }
    bool owner() const {return m_sharedContext ? m_owner && final_perf::currentThread()==m_owner : emscripten_is_main_runtime_thread() && emscripten_is_main_browser_thread();}
    bool current() const {
        if(!owner() || !m_context || m_open.lost())return false;
        if(m_sharedContext) {
            const auto context=static_cast<SDL_GLContext>(m_sharedContext.get());
            if(SDL_GL_GetCurrentContext()==context && SDL_GL_GetCurrentWindow()==m_sdlWindow)return true;
            diagnostics::add(diagnostics::MakeCurrent);
            return SDL_GL_MakeCurrent(m_sdlWindow,context);
        }
        return emscripten_webgl_make_context_current(m_context)==EMSCRIPTEN_RESULT_SUCCESS;
    }
    bool allocate(int width,int height,int aux,bool testFailure=false) {
        SurfaceLayout layout;
        if(!current() || m_fbo[0] || !SurfaceLayout::checked(width,height,layout) ||
           width>maxTexture || height>maxTexture || width>maxRenderbuffer || height>maxRenderbuffer ||
           width>maxViewport[0] || height>maxViewport[1] || uint64_t(layout.rgbaBytes)*(2+(aux?1:0))>FramebufferBudgetBytes)return false;
        glGenFramebuffers(2,m_fbo.data());glGenTextures(2,m_color.data());
        if(aux) {glGenRenderbuffers(1,&m_depth);glBindRenderbuffer(GL_RENDERBUFFER,m_depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);}
        bool complete=true;
        for(unsigned i=0;i<2;++i) {
            glBindTexture(GL_TEXTURE_2D,m_color[i]);glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,width,height);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            glBindFramebuffer(GL_FRAMEBUFFER,m_fbo[i]);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,m_color[i],0);
            if(aux)glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,m_depth);
            if(testFailure && i==0) {
                const auto fbo=m_fbo[0],color=m_color[0],depth=m_depth;
                releaseBuffers();
                const bool clean=!glIsFramebuffer(fbo) && !glIsTexture(color) && !glIsRenderbuffer(depth);
                m_testCleanup=clean;
                std::fprintf(stderr,"[controlled-failure-on-real-context] after first FBO; all partial objects deleted=%u; NOT an observed GPU allocation failure\n",unsigned(clean));
                return false;
            }
            const bool attached=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
            complete=complete && attached;
        }
        const auto error=glGetError();
        if(!complete || error!=GL_NO_ERROR) {std::fprintf(stderr,"[webgl-open-failed] FBO complete=%u error=0x%x\n",unsigned(complete),error);releaseBuffers();return false;}
        m_width=width;m_height=height;glViewport(0,0,width,height);
        GLint bits=0;glGetIntegerv(GL_DEPTH_BITS,&bits);
        if((aux && bits!=24) || (!aux && bits!=0)) {releaseBuffers();return false;}
        std::fprintf(stderr,"[webgl-storage] RGBA8 color targets, actualDepthBits=%d logicalDepthInput=16-bit-normalized error=0x%x\n",bits,glGetError());return true;
    }
    bool verifyModes(ModeMask candidates,bool scratch) {
        m_availableModes=0;
        for(size_t i=0;i<std::size(Modes);++i) {
            if(!(candidates&modeBit(i)))continue;
            const auto& mode=Modes[i];
            // Validate the actual two-color/depth configuration. Allocation is
            // sequential so 1440p and 2160p targets never coexist during discovery.
            if(!allocate(mode.width,mode.height,1)) {
                // A driver may flag more than one error for a failed allocation.
                // Consume the probe's errors before attempting the next mode.
                for(unsigned error=0;error<8 && glGetError()!=GL_NO_ERROR;++error) {}
                if(m_open.lost())return false;
                continue;
            }
            bool drawable=true;
            if(scratch && mode.width>1920) {
                int width=0,height=0;
                // A browser may clamp its drawing buffer below WebGL's FBO limits.
                drawable=emscripten_set_canvas_element_size("#glide3-canvas",mode.width,mode.height)==EMSCRIPTEN_RESULT_SUCCESS &&
                    emscripten_webgl_get_drawing_buffer_size(m_context,&width,&height)==EMSCRIPTEN_RESULT_SUCCESS &&
                    width==mode.width && height==mode.height;
                if(emscripten_set_canvas_element_size("#glide3-canvas",640,480)!=EMSCRIPTEN_RESULT_SUCCESS) {
                    releaseBuffers();
                    return false;
                }
            }
            releaseBuffers();
            if(drawable && glGetError()==GL_NO_ERROR)m_availableModes|=modeBit(i);
        }
        // EA needs its 640x480 display mode even if a larger one is unavailable.
        return (m_availableModes&modeBitFor(7))!=0;
    }
    void releaseBuffers() {
        if(current()) {glBindFramebuffer(GL_FRAMEBUFFER,0);glDeleteFramebuffers(2,m_fbo.data());glDeleteTextures(2,m_color.data());if(m_depth)glDeleteRenderbuffers(1,&m_depth);}
        m_fbo={};m_color={};m_depth=0;m_width=0;m_height=0;
    }
public:
    bool startupImageTrace=false;
    mutable bool publicationProof=false;
    int maxTexture=0,maxRenderbuffer=0,maxViewport[2]={},textureUnits=0,depthBits=0;
    ~WebGLDevice() {destroy();}
    bool verified() const {return m_verified && !m_open.lost();}
    ModeMask availableModes() const {return verified()?m_availableModes:0;}
    bool onOwnerThread() const {return owner();}
    bool borrowed() const {return bool(m_sharedContext);}
    // Only the integrated dispatcher calls this, after proving the VM lock is
    // held. The physical WebGL context stays on the browser; SDL proxies each
    // serial guest caller, as the existing DirectDraw renderer already does.
    bool acquireSerializedSDL() {
        diagnostics::Scope measured(diagnostics::Lease);
        diagnostics::add(diagnostics::ContextAcquires);
        if(!m_sharedContext || (m_owner && !owner()))return false;
        m_owner=final_perf::currentThread();
        if(!current()){m_owner=0;return false;}
        if(m_lastLease!=m_owner && m_leaseReports++<16)
            std::fprintf(stderr,"[glide3-game-lease] serialized SDL acquire prior=%llu owner=%llu physical=browser-main\n",(unsigned long long)m_lastLease,(unsigned long long)m_owner);
        m_lastLease=m_owner;return true;
    }
    bool releaseSerializedSDL() {
        diagnostics::Scope measured(diagnostics::Lease);
        diagnostics::add(diagnostics::ContextReleases);
        if(!m_sharedContext || !owner())return false;
        glBindFramebuffer(GL_FRAMEBUFFER,0);glDisable(GL_SCISSOR_TEST);
        diagnostics::add(diagnostics::MakeCurrent);
        const bool result=SDL_GL_MakeCurrent(m_sdlWindow,nullptr);if(result)m_owner=0;return result;
    }
    uint32_t token() const {return m_open.token();}
    int width() const {return m_width;}
    int height() const {return m_height;}
    int diagnosticContext() const {return m_context;}
    void reportClip(const std::array<uint32_t,4>& clip){
        // Distinct applied clips only, bounded per opened context. Scissor is
        // separate from the full target viewport; never resize for the mirror.
        for(unsigned i=0;i<m_clipReports;++i)if(m_reportedClips[i]==clip)return;
        if(m_clipReports==m_reportedClips.size())return;
        m_reportedClips[m_clipReports++]=clip;
        const bool full=clip==std::array<uint32_t,4>{0,0,uint32_t(m_width),uint32_t(m_height)};
        std::fprintf(stderr,"[glide3-pass-extent] token=0x%x target=%dx%d viewport=full-target clip=%u,%u,%u,%u kind=%s (subrect includes native mirror/HUD passes, camera identity not inferred)\n",token(),m_width,m_height,clip[0],clip[1],clip[2],clip[3],full?"full-target":"subrect");
    }
#ifdef GLIDE3_FRAME_CAPTURE_TEST
    void failNextOpenForTest(){m_failNextOpen=true;}
#endif
    bool bindTarget(uint32_t buffer) const {
        if(!token() || !current() || buffer>1)return false;
        glBindFramebuffer(GL_FRAMEBUFFER,m_fbo[buffer]);glViewport(0,0,m_width,m_height);return true;
    }
    bool hasDepth() const {return m_depth!=0;}
    bool finish() const {
        diagnostics::Scope measured(diagnostics::Finish);const bool report=diagnostics::report(diagnostics::Finishes);
        if(!token() || !current())return false;
        glFinish(); // SDK VOID_SYNC_GL_FUNCTION: browser execution returns before the pthread resumes.
        const auto error=glGetError();
        if(report || error!=GL_NO_ERROR)std::fprintf(stderr,"[glide3-finish] glFinish completed on owner context, synchronous proxy; NOT flush or compositor wait; error=0x%x\n",error);
        return error==GL_NO_ERROR;
    }
    bool readSurface(uint32_t buffer,std::vector<uint8_t>& top) const {
        diagnostics::Scope measured(diagnostics::Readback);diagnostics::add(diagnostics::Readbacks);
        if(buffer>1 || !token() || !current() || !finish())return false;
        GLint read=0,draw=0;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);
        std::vector<uint8_t> bottom(size_t(m_width)*m_height*4);glBindFramebuffer(GL_FRAMEBUFFER,m_fbo[buffer]);
        glReadPixels(0,0,m_width,m_height,GL_RGBA,GL_UNSIGNED_BYTE,bottom.data());
        const auto error=glGetError();glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
        if(error!=GL_NO_ERROR)return false;
        top.resize(bottom.size());
        for(int y=0;y<m_height;++y)std::memcpy(top.data()+size_t(y)*m_width*4,bottom.data()+size_t(m_height-1-y)*m_width*4,size_t(m_width)*4);
        return true; // synchronous readPixels; guest cannot see unfinished data
    }
    bool writeSurface(uint32_t buffer,const std::vector<uint8_t>& top) const {
        if(buffer==0)diagnostics::add(diagnostics::FrontWrites);
        if(buffer>1 || !token() || !current() || top.size()!=size_t(m_width)*m_height*4)return false;
        GLint read=0,draw=0,texture=0,alignment=0;
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);glGetIntegerv(GL_UNPACK_ALIGNMENT,&alignment);
        const bool scissor=glIsEnabled(GL_SCISSOR_TEST);glDisable(GL_SCISSOR_TEST);
        std::vector<uint8_t> bottom(top.size());
        for(int y=0;y<m_height;++y)std::memcpy(bottom.data()+size_t(y)*m_width*4,top.data()+size_t(m_height-1-y)*m_width*4,size_t(m_width)*4);
        GLuint image=0,framebuffer=0;glGenTextures(1,&image);glBindTexture(GL_TEXTURE_2D,image);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,m_width,m_height,0,GL_RGBA,GL_UNSIGNED_BYTE,bottom.data());
        glGenFramebuffers(1,&framebuffer);glBindFramebuffer(GL_READ_FRAMEBUFFER,framebuffer);
        glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,image,0);
        const bool complete=glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        if(complete) {glBindFramebuffer(GL_DRAW_FRAMEBUFFER,m_fbo[buffer]);glBlitFramebuffer(0,0,m_width,m_height,0,0,m_width,m_height,GL_COLOR_BUFFER_BIT,GL_NEAREST);}
        const auto error=glGetError();
        glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
        glDeleteFramebuffers(1,&framebuffer);glDeleteTextures(1,&image);glBindTexture(GL_TEXTURE_2D,texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT,alignment);if(scissor)glEnable(GL_SCISSOR_TEST);
        if(complete && error==GL_NO_ERROR) stable::written(buffer);
        return complete && error==GL_NO_ERROR && (buffer!=0 || publishFront(0)); // no depth/blend/pixel pipeline
    }
    bool publishFront(uint32_t interval) const {
        diagnostics::Scope measured(diagnostics::Present);
        if(!token() || !current() || interval>1)return false;
        const bool blocked=!stable::mayPublish(0);
        if(blocked) return true;
        glDisable(GL_SCISSOR_TEST);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,m_fbo[0]);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
        glBlitFramebuffer(0,0,m_width,m_height,0,0,m_width,m_height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        // Explicit one-shot diagnostic before swap/commit can invalidate the
        // default drawing buffer. It compares the actual published RGB image,
        // not a center sample or a prediction, and is excluded from timings.
        if(publicationProof) {
            publicationProof=false;
            diagnostics::Scope measured(diagnostics::Readback);
            std::vector<uint8_t> front(size_t(m_width)*m_height*4),screen(front.size());
            glBindFramebuffer(GL_READ_FRAMEBUFFER,m_fbo[0]);
            diagnostics::add(diagnostics::Readbacks);glReadPixels(0,0,m_width,m_height,GL_RGBA,GL_UNSIGNED_BYTE,front.data());
            glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
            diagnostics::add(diagnostics::Readbacks);glReadPixels(0,0,m_width,m_height,GL_RGBA,GL_UNSIGNED_BYTE,screen.data());
            glBindFramebuffer(GL_READ_FRAMEBUFFER,m_fbo[0]);
            size_t different=0;uint32_t fh=2166136261u,sh=fh;
            for(size_t i=0;i<front.size();i+=4){bool mismatch=false;for(unsigned c=0;c<3;++c){fh=(fh^front[i+c])*16777619u;sh=(sh^screen[i+c])*16777619u;mismatch=mismatch || front[i+c]!=screen[i+c];}different+=mismatch;}
            std::fprintf(stderr,"[menu-publication-proof] oneShot=1 pixels=%zu frontFBO=%u target=default beforeSwapCommit=1 frontRGBHash=0x%08x defaultRGBHash=0x%08x differentRGBPixels=%zu alphaExcluded=opaqueCanvas (diagnostic sync, excluded from timing; not compositor readback)\n",front.size()/4,m_fbo[0],fh,sh,different);
        }
        const auto error=glGetError();
        if(error==GL_NO_ERROR && m_sdlWindow && !SDL_GL_SwapWindow(m_sdlWindow))return false;
        if(error==GL_NO_ERROR && m_sdlWindow && emscripten_webgl_commit_frame()!=EMSCRIPTEN_RESULT_SUCCESS)return false;
        if(startupImageTrace && m_imageReports++<6) {
            GLint read=0,draw=0,viewport[4];glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);glGetIntegerv(GL_VIEWPORT,viewport);
            const auto front=pixel(0,m_width/2,m_height/2),canvas=presentedPixel(m_width/2,m_height/2);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
            glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
            std::fprintf(stderr,"[startup-present-sample] center=%d,%d front=%u,%u,%u,%u canvas=%u,%u,%u,%u readError=0x%x (sample, not full-surface hash)\n",m_width/2,m_height/2,front[0],front[1],front[2],front[3],canvas[0],canvas[1],canvas[2],canvas[3],glGetError());
        }
        if(diagnostics::verbose || error!=GL_NO_ERROR)std::fprintf(stderr,"[glide3-present] front image published; interval=%u opaque canvas, SDL commit if borrowed; browser controls display cadence; error=0x%x\n",interval,error);
        if(error==GL_NO_ERROR) { diagnostics::presented(); adaptive::presented(); final_perf::presented(); }
        return error==GL_NO_ERROR;
    }
    bool present(uint32_t interval) {
        final_perf::Present measuredPresentation;
        diagnostics::add(diagnostics::Swaps);
        if(!token() || !current() || interval>1)return false;
        stable::swap(m_fbo[0],m_fbo[1]);
        std::swap(m_fbo[0],m_fbo[1]);std::swap(m_color[0],m_color[1]);return publishFront(interval);
    }
    std::array<uint8_t,4> presentedPixel(int x,int y) const {
        std::array<uint8_t,4> out{};if(!token() || !current() || x<0 || y<0 || x>=m_width || y>=m_height)return out;
        glBindFramebuffer(GL_FRAMEBUFFER,0);glReadPixels(x,m_height-1-y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,out.data());return out;
    }
    std::array<uint8_t,4> pixel(uint32_t buffer,int x,int y) const {
        std::array<uint8_t,4> result{};
        if(!bindTarget(buffer) || x<0 || y<0 || x>=m_width || y>=m_height)return result;
        glReadPixels(x,m_height-1-y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,result.data());return result;
    }
    bool partialFailureTest() {
        // Explicit injection used ONLY by --webgl-contracts, never THRASH init.
        return !allocate(640,480,1,true) && m_testCleanup && !m_fbo[0] && !m_color[0] && !m_depth && !token();
    }
    bool probe() {
        if(!owner() || m_context || m_open.lost() || !EM_ASM_INT({return typeof document!=="undefined";}))return false;
        EmscriptenWebGLContextAttributes requested;
        emscripten_webgl_init_context_attributes(&requested);
        requested.majorVersion=2;requested.minorVersion=0;requested.alpha=EM_FALSE;
        requested.depth=EM_TRUE;requested.stencil=EM_FALSE;requested.antialias=EM_FALSE;
        requested.enableExtensionsByDefault=EM_FALSE;requested.proxyContextToMainThread=EMSCRIPTEN_WEBGL_CONTEXT_PROXY_DISALLOW;
        if(emscripten_set_canvas_element_size("#glide3-canvas",640,480)!=EMSCRIPTEN_RESULT_SUCCESS)return false;
        m_context=emscripten_webgl_create_context("#glide3-canvas",&requested);
        if(!current()) {destroy();return false;}
        emscripten_set_webglcontextlost_callback("#glide3-canvas",this,EM_FALSE,lost);
        emscripten_set_webglcontextrestored_callback("#glide3-canvas",this,EM_FALSE,restored);
        // Emscripten6.0.13 get_context_attributes copies optional
        // `desynchronized` undefined in Safari into HEAP8 (ASSERTIONS failure).
        // Query the required standard booleans from the SAME existing canvas
        // context; do not change SDK/generated JS or invent optional attributes.
        const auto actual=glide3_probe_attributes();
        if(!(actual&1) || !(actual&2)) {destroy();return false;}
        glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxTexture);glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE,&maxRenderbuffer);
        glGetIntegerv(GL_MAX_VIEWPORT_DIMS,maxViewport);glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS,&textureUnits);
        glGetIntegerv(GL_DEPTH_BITS,&depthBits);
        int width=0,height=0;
        const bool drawingBuffer=emscripten_webgl_get_drawing_buffer_size(m_context,&width,&height)==EMSCRIPTEN_RESULT_SUCCESS && width==640 && height==480;
        const auto error=glGetError();
        std::fprintf(stderr,"[webgl-measured] owner=browser-main runtimeMain=1 proxy=disallowed WebGL=%d depth=%d depthBits=%d antialias=%d drawingBuffer=%dx%d maxTexture=%d maxRenderbuffer=%d maxViewport=%dx%d fragmentTextureUnits=%d error=0x%x\n",
            2,int(bool(actual&2)),depthBits,int(bool(actual&4)),width,height,maxTexture,maxRenderbuffer,maxViewport[0],maxViewport[1],textureUnits,error);
        if(error!=GL_NO_ERROR || !drawingBuffer || depthBits<16 || textureUnits<1 || maxTexture<856 || maxRenderbuffer<856 || maxViewport[0]<856 || maxViewport[1]<600) {destroy();return false;}
        if(!verifyModes(AllModes,true)) {destroy();return false;}
        m_verified=true;return true;
    }
    // Game preview: borrow SDL's existing context. Calls stay on its owning
    // pthread; Emscripten proxies GL to the browser through OFFSCREEN_FRAMEBUFFER.
    // Independently owned FBOs/state, no Glide2 renderer object or atlas reuse.
    bool attachSDL(uint32_t window,SDL_Window* native,std::shared_ptr<void> context,ModeMask candidates) {
        if(m_context || !native || !context)return false;
        m_owner=final_perf::currentThread();m_sdlWindow=native;m_sharedContext=std::move(context);m_window=window;
        if(!SDL_GL_MakeCurrent(native,static_cast<SDL_GLContext>(m_sharedContext.get())))return false;
        m_context=emscripten_webgl_get_current_context();if(!current())return false;
        const bool opaque=MAIN_THREAD_EM_ASM_INT({
            var entry=GL.getContext($0);var gl=entry&&entry.GLctx;
            var attrs=gl&&gl.getContextAttributes();
            var message='[glide3-game-context-attributes] '+JSON.stringify(attrs||null);
            if(Module.print)Module.print(message);else console.log(message);
            return attrs&&attrs.alpha===false?1:0;
        },m_context)!=0;
        if(!opaque) {
            std::fputs("[glide3-game-context-failed] borrowed canvas is not verified opaque; refusing page-alpha composition\n",stderr);
            return false;
        }
        glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxTexture);glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE,&maxRenderbuffer);
        glGetIntegerv(GL_MAX_VIEWPORT_DIMS,maxViewport);glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS,&textureUnits);
        glGetIntegerv(GL_DEPTH_BITS,&depthBits);
        int width=0,height=0;const bool buffer=emscripten_webgl_get_drawing_buffer_size(m_context,&width,&height)==EMSCRIPTEN_RESULT_SUCCESS;
        std::fprintf(stderr,"[glide3-game-context] owner=%llu runtimeMain=%d browserMain=%d SDLshared=1 handle=%lu backing=%dx%d maxTexture=%d depthBits=%d proxy=existing-SDL error=0x%x\n",(unsigned long long)m_owner,emscripten_is_main_runtime_thread(),emscripten_is_main_browser_thread(),m_context,width,height,maxTexture,depthBits,glGetError());
        if(!buffer || !m_context || textureUnits<1 || maxTexture<856 || maxRenderbuffer<856 || maxViewport[0]<856 || maxViewport[1]<600)return false;
        if(!verifyModes(candidates,false))return false;
        m_verified=true;return true;
    }
    uint32_t open(uint32_t window,int32_t resolution,int32_t refresh,int32_t color,int32_t origin,int32_t colors,int32_t aux) {
        if(!verified() || !owner() || window!=m_window || token() || !(availableModes()&modeBitFor(resolution)) || !validOpen(resolution,refresh,color,origin,colors,aux))return 0;
        const auto* mode=modeFor(resolution);
        int oldWidth=0,oldHeight=0;GLint oldViewport[4]{};
        if(m_sdlWindow){if(!SDL_GetWindowSize(m_sdlWindow,&oldWidth,&oldHeight))return 0;}
        else if(emscripten_get_canvas_element_size("#glide3-canvas",&oldWidth,&oldHeight)!=EMSCRIPTEN_RESULT_SUCCESS)return 0;
        glGetIntegerv(GL_VIEWPORT,oldViewport);
        auto resize=[&](int w,int h){return m_sdlWindow?SDL_SetWindowSize(m_sdlWindow,w,h):emscripten_set_canvas_element_size("#glide3-canvas",w,h)==EMSCRIPTEN_RESULT_SUCCESS;};
        bool resized=false;
        auto rollback=[&]{
            releaseBuffers();const bool restored=!resized || resize(oldWidth,oldHeight);
            glViewport(oldViewport[0],oldViewport[1],oldViewport[2],oldViewport[3]);
            std::fprintf(stderr,"[webgl-open-failed] requested=%dx%d noToken=1 buffersReleased=1 oldBacking=%dx%d restored=%u SDL=\"%s\"\n",mode->width,mode->height,oldWidth,oldHeight,unsigned(restored),m_sdlWindow?SDL_GetError():"not-SDL");
            return 0u;
        };
        bool inject=false;
#ifdef GLIDE3_FRAME_CAPTURE_TEST
        inject=m_failNextOpen;m_failNextOpen=false;
#endif
        // Stage GPU attachments before changing the browser's source size.
        if(!allocate(mode->width,mode->height,aux,inject))return rollback();
        resized=true;if(!resize(mode->width,mode->height))return rollback();
        int width=0,height=0;
        if(emscripten_webgl_get_drawing_buffer_size(m_context,&width,&height)!=EMSCRIPTEN_RESULT_SUCCESS || width!=mode->width || height!=mode->height)return rollback();
        glViewport(0,0,width,height);GLint viewport[4]{};glGetIntegerv(GL_VIEWPORT,viewport);
        if(viewport[0] || viewport[1] || viewport[2]!=width || viewport[3]!=height || glGetError()!=GL_NO_ERROR)return rollback();
        const auto result=m_open.commit();if(!result)return rollback();
        m_clipReports=0;
        glBindFramebuffer(GL_FRAMEBUFFER,0); // do not leave our FBO bound for DirectDraw
        std::fprintf(stderr,"[webgl-open] token=0x%x resolution=0x%08x target=%dx%d backing=%dx%d drawingBuffer=%dx%d viewport=%d,%d,%d,%d colors=2 RGBA8 aux=%d depthStorage=%s guestOrigin=upper-left; opening only, draw contract separate\n",result,resolution,m_width,m_height,width,height,width,height,viewport[0],viewport[1],viewport[2],viewport[3],aux,aux?"DEPTH_COMPONENT24":"none");
        MAIN_THREAD_EM_ASM({var c=GL.getContext($0);var gl=c&&c.GLctx;var canvas=gl&&gl.canvas;var box=canvas&&canvas.getBoundingClientRect();
            var text='[glide3-canvas-extent] '+JSON.stringify({token:$1,backing:canvas?[canvas.width,canvas.height]:null,drawingBuffer:gl?[gl.drawingBufferWidth,gl.drawingBufferHeight]:null,css:box?[box.width,box.height]:null,dpr:devicePixelRatio,cssOnlyScaling:true});
            if(Module.print)Module.print(text);else console.log(text);
        },m_context,result);
        return result;
    }
    bool close(uint32_t token) {if(!owner() || !m_open.close(token))return false;releaseBuffers();std::fprintf(stderr,"[webgl-close] token=0x%x buffers released\n",token);return true;}
    bool pattern() {
        if(!token() || !m_depth || !current())return false;
        // Synthetic depth test: red near triangle, then green farther triangle.
        // A correct LESS depth test leaves the sampled center red.
        const char* vs="#version 300 es\nprecision highp float; uniform float z; void main(){vec2 p[3]=vec2[3](vec2(-1,-1),vec2(3,-1),vec2(-1,3)); gl_Position=vec4(p[gl_VertexID],z,1);}";
        const char* fs="#version 300 es\nprecision highp float; uniform vec4 color; out vec4 outColor; void main(){outColor=color;}";
        const GLuint vertex=glCreateShader(GL_VERTEX_SHADER),fragment=glCreateShader(GL_FRAGMENT_SHADER),program=glCreateProgram();
        glShaderSource(vertex,1,&vs,nullptr);glCompileShader(vertex);glShaderSource(fragment,1,&fs,nullptr);glCompileShader(fragment);
        glAttachShader(program,vertex);glAttachShader(program,fragment);glLinkProgram(program);
        GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);
        bool passed=false;
        if(ok) {
            GLuint vao=0;glGenVertexArrays(1,&vao);glBindVertexArray(vao);glUseProgram(program);
            glBindFramebuffer(GL_FRAMEBUFFER,m_fbo[1]);glViewport(0,0,m_width,m_height);
            glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glDepthMask(GL_TRUE);glClearDepthf(1);
            glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            const auto z=glGetUniformLocation(program,"z"),color=glGetUniformLocation(program,"color");
            glUniform1f(z,-0.5f);glUniform4f(color,1,0,0,1);glDrawArrays(GL_TRIANGLES,0,3);
            glUniform1f(z,0.5f);glUniform4f(color,0,1,0,1);glDrawArrays(GL_TRIANGLES,0,3);
            uint8_t pixel[4]={};glReadPixels(m_width/2,m_height/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
            const auto error=glGetError();passed=pixel[0]==255 && pixel[1]==0 && pixel[2]==0 && pixel[3]==255 && error==GL_NO_ERROR;
            std::fprintf(stderr,"[synthetic-pattern] rgba=%u,%u,%u,%u near-red/far-green LESS passed=%u error=0x%x; NOT NFS rendering\n",pixel[0],pixel[1],pixel[2],pixel[3],unsigned(passed),error);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,m_fbo[1]);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
            glBlitFramebuffer(0,0,m_width,m_height,0,0,m_width,m_height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            glDisable(GL_DEPTH_TEST);glUseProgram(0);glBindVertexArray(0);glDeleteVertexArrays(1,&vao);
        } else {char log[1024]={};glGetProgramInfoLog(program,sizeof(log),nullptr,log);std::fprintf(stderr,"[synthetic-pattern] link failed: %s\n",log);}
        glDeleteProgram(program);glDeleteShader(vertex);glDeleteShader(fragment);return passed;
    }
    void destroy() {
        if(!owner())return;
        if(token())close(token());else releaseBuffers();
        if(m_context && !m_sharedContext) {emscripten_set_webglcontextlost_callback("#glide3-canvas",nullptr,EM_FALSE,nullptr);emscripten_set_webglcontextrestored_callback("#glide3-canvas",nullptr,EM_FALSE,nullptr);emscripten_webgl_make_context_current(0);emscripten_webgl_destroy_context(m_context);}
        m_context=0;m_sharedContext.reset();m_sdlWindow=nullptr;
        m_verified=false;
    }
};
}
