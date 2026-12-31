#pragma once
#include "draw_contract.h"
#include "scope.h"
#include "vertex_jobs.h"
#include "line_geometry.h"
#include "program_uniforms.h"
#include "texture_arena.h"
#include "webgl_device.h"
#include "vertex_batch.h"
#include "state_delta.h"
#include "texture_sampling.h"
#include "cost_audit.h"
#include "graphics_audit.h"
#include <lib/webfog.h>
#include <map>
#include <cstdlib>
#include <cstring>
#ifdef GLIDE3_DRAW_TIMING_AB
#include "draw_timing_experiment.h"
#endif
#if defined(NFS_GLIDE3_GAME_PREVIEW) || defined(GLIDE3_FRAME_CAPTURE_TEST)
#include "frame_capture_packet.h"
#endif
#ifdef NFS_GLIDE3_GAME_PREVIEW
#include "race_clock_bridge.h"
#endif

namespace driver_glide3 {
class DrawPipeline {
    struct Texture {GLuint object;int lod,width,height,format;uint32_t reserved;unsigned alphaMin=255,alphaMax=255;TextureSampling sampling{};};
    WebGLDevice& device;
    TextureArena& arena;
    std::map<uint32_t,Texture> textures;
    std::optional<uint32_t> source;
    GLuint program=0,vao=0,vbo=0;
    ProgramUniforms uniforms;
    uint32_t programContext=0;
    bool pendingDraw=false;
    uint64_t drawSerial=0,lastRevision=0;
    uint32_t lastSource=0;
    bool lastLine=false;
    ReferenceWState wState;
    unsigned fogReports=0;
    const char* uploadError="none";
    const char* bindingError="none";
    bool clearTraceDone=false;
    unsigned menuClearCount=0;
    bool nativeScope=false,serializedLease=false,applied=false;
    uint64_t samplingEpoch=1;
    void beginSamplingEpoch(){
        if(++samplingEpoch==0){for(auto& item:textures)item.second.sampling.invalidate();samplingEpoch=1;}
    }
    VertexBatch batch;
    cost::Category batchCategory=cost::Unknown;
    DrawState appliedState;
        GLuint appliedTexture=0;
#include "queue_members.inc"
    void observeGraphics(const DrawState& s,cost::Category category,unsigned count) {
        using namespace graphics_audit;
        if(!enabled || !bank.select(unsigned(category),count))return;
        const bool textured=s.colorCombine.value_or(0) || s.alphaCombine.value_or(0);
        const Texture* metadata=nullptr;
        if(textured && source){const auto it=textures.find(*source);if(it!=textures.end())metadata=&it->second;}
        constexpr uint32_t unknown=0xffffffff;
        const auto clip=*s.clip,blend=*s.blend;
        const auto& fog=s.fogData;
        uint32_t biasBits=unknown;if(s.lodBias){const float v=*s.lodBias;std::memcpy(&biasBits,&v,sizeof(v));}
        // No GL/guest queries. CPU cull can vary inside an otherwise identical
        // GPU batch, so do not attribute one native cull value to the batch.
        const Key key={device.token(),textured?source.value_or(0):0,metadata?metadata->object:0,
            metadata?uint32_t(metadata->format):unknown,metadata?uint32_t(metadata->width):0,metadata?uint32_t(metadata->height):0,
            metadata?uint32_t(metadata->lod):unknown,metadata?uint32_t(metadata->lod):unknown,
            metadata?metadata->alphaMin:0,metadata?metadata->alphaMax:0,uint32_t(*s.renderBuffer),uint32_t(device.width()),uint32_t(device.height()),
            clip[0],clip[1],clip[2],clip[3],uint32_t(*s.depthMode),uint32_t(*s.depthFunc),uint32_t(*s.depthWrite),unknown,
            uint32_t(*s.colorCombine),uint32_t(*s.alphaCombine),uint32_t(*s.alphaFunc),uint32_t(s.alphaRef.value_or(0)),
            blend[0],blend[1],blend[2],blend[3],uint32_t(*s.dither),uint32_t(*s.filter),uint32_t(*s.clampS),uint32_t(*s.clampT),
            uint32_t(s.mipmap.value_or(-1)),biasBits,fog.mode,uint32_t(fog.tableLoaded),uint32_t(fog.level),fog.color,fog.tableHash()};
        bank.state(unsigned(category),count,key);
    }
    bool setup() {
        if(program) {
            if(uniforms.matches(program,device.token()))return true;
            uniforms.invalidate();
            std::fputs("[glide3-program-lifetime] stale/lost context: cached locations rejected\n",stderr);return false;
        }
        const char* vertex=R"(#version 300 es
precision highp float;
layout(location=0) in vec4 position;
layout(location=1) in vec4 color;
layout(location=2) in vec2 st;
uniform vec2 viewport;
out vec4 affineColor;
out vec2 uv;
void main(){
 float q=position.w;
 vec2 ndc=vec2(2.0*position.x/viewport.x-1.0,1.0-2.0*position.y/viewport.y);
 gl_Position=vec4(ndc,position.z*2.0-1.0,1.0)/q;
 affineColor=color/q;
 uv=st/(256.0*q);
})";
        const std::string fragment=std::string(R"(#version 300 es
precision highp float;
precision highp int;
in vec4 affineColor;
in vec2 uv;
uniform sampler2D tex;
uniform ivec2 combine;
uniform int alphaFunction;
uniform float alphaReference;
uniform bool fogEnabled;
uniform int fogLevel;
uniform float fogTable[64];
uniform vec3 fogColor;
)")+NFS_FOG_POSITION_GLSL+NFS_FOG_LEVEL_GLSL+R"(
out vec4 result;
bool compareAlpha(float a){
 if(alphaFunction==0)return false;
 if(alphaFunction==1)return a<alphaReference;
 if(alphaFunction==2)return a==alphaReference;
 if(alphaFunction==3)return a<=alphaReference;
 if(alphaFunction==4)return a>alphaReference;
 if(alphaFunction==5)return a!=alphaReference;
 if(alphaFunction==6)return a>=alphaReference;
 return true;
}
void main(){
 vec4 color=clamp(affineColor*gl_FragCoord.w,0.0,1.0);
 vec4 sampleColor=texture(tex,uv);
 result=vec4(color.rgb*(combine.x==1?sampleColor.rgb:vec3(1)),color.a*(combine.y==1?sampleColor.a:1.0));
 if(!compareAlpha(result.a))discard;
 // clip W = 1 / guest Q. gl_FragCoord.w is therefore screen-linear Q,
 // not a smooth varying of Q (which would apply perspective twice).
 if(fogEnabled && fogLevel!=0){
   float p=fogTablePosition(gl_FragCoord.w);
   int lo=int(p);
   float f=mix(fogTable[lo],fogTable[min(lo+1,63)],fract(p));
   if(fogLevel!=1) f=fogLevelOpacity(f,fogLevel);
   result.rgb=mix(result.rgb,fogColor,f);
 }
})";
        uniforms.invalidate(); // also required before any future relink
        GLuint shaders[2]={glCreateShader(GL_VERTEX_SHADER),glCreateShader(GL_FRAGMENT_SHADER)};
        glShaderSource(shaders[0],1,&vertex,nullptr);glCompileShader(shaders[0]);
        const char* fragmentSource=fragment.c_str();
        glShaderSource(shaders[1],1,&fragmentSource,nullptr);glCompileShader(shaders[1]);
        bool compiled=true;
        for(auto shader:shaders){GLint ok=0;if(shader)glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);if(!ok){char log[2048]={};if(shader)glGetShaderInfoLog(shader,sizeof(log),nullptr,log);std::fprintf(stderr,"[glide3-shader-failed] compile: %s\n",log);compiled=false;}}
        GLuint candidate=compiled?glCreateProgram():0,candidateVao=0,candidateVbo=0;
        GLint linked=0;
        if(candidate){glAttachShader(candidate,shaders[0]);glAttachShader(candidate,shaders[1]);glLinkProgram(candidate);glGetProgramiv(candidate,GL_LINK_STATUS,&linked);}
        if(!linked && candidate){char log[2048]={};glGetProgramInfoLog(candidate,sizeof(log),nullptr,log);std::fprintf(stderr,"[glide3-shader-failed] link: %s\n",log);}
        glDeleteShader(shaders[0]);glDeleteShader(shaders[1]);
        const bool located=linked && uniforms.link(candidate,device.token(),[&](const char* name){
            const auto location=glGetUniformLocation(candidate,name);
            if(location<0)std::fprintf(stderr,"[glide3-uniform-missing] program=%u context=0x%x required=%s\n",candidate,device.token(),name);
            return location;
        });
        if(located){glGenVertexArrays(1,&candidateVao);glGenBuffers(1,&candidateVbo);}
        const auto error=glGetError();
        if(!located || !candidateVao || !candidateVbo || error!=GL_NO_ERROR){
            std::fprintf(stderr,"[glide3-program-failed] linked=%d uniforms=%u vao=%u vbo=%u error=0x%x\n",linked,unsigned(located),candidateVao,candidateVbo,error);
            if(candidateVao)glDeleteVertexArrays(1,&candidateVao);if(candidateVbo)glDeleteBuffers(1,&candidateVbo);if(candidate)glDeleteProgram(candidate);
            uniforms.invalidate();return false;
        }
        program=candidate;vao=candidateVao;vbo=candidateVbo;programContext=device.token();
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glEnableVertexAttribArray(0);glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,sizeof(GPUVertex),nullptr);
        glEnableVertexAttribArray(1);glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,sizeof(GPUVertex),reinterpret_cast<const void*>(16));
        glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(GPUVertex),reinterpret_cast<const void*>(32));
        if(glGetError()!=GL_NO_ERROR)return false;
        std::fprintf(stderr,"[glide3-program-linked] program=%u context=0x%x cachedUniforms=9 valuesRemainPerDraw=1\n",program,programContext);return true;
    }
    static GLenum comparison(int value) {return GLenum(GL_NEVER+value);}
    static GLenum blendFactor(uint32_t value) {switch(value){case 0:return GL_ZERO;case 1:return GL_SRC_ALPHA;case 4:return GL_ONE;case 5:return GL_ONE_MINUS_SRC_ALPHA;default:return 0;}}
public:
    explicit DrawPipeline(WebGLDevice& device,TextureArena& arena):device(device),arena(arena) {}
    ~DrawPipeline() {clear();}
    // Valid only within proven pure native draw exports: no yield, callback,
    // upload, surface access or presentation can mutate this context there.
    void beginNativeScope(){NFS2_ASSERT(!nativeScope);nativeScope=true;if(!serializedLease){applied=false;beginSamplingEpoch();}}
    void endNativeScope(){NFS2_ASSERT(nativeScope);nativeScope=false;if(!serializedLease){NFS2_ASSERT(flushBatch());applied=false;}}
    void beginSerializedLease(){NFS2_ASSERT(!serializedLease && batch.empty());serializedLease=true;applied=false;beginSamplingEpoch();}
    void endSerializedLease(){NFS2_ASSERT(serializedLease);NFS2_ASSERT(flushBatch());serializedLease=false;applied=false;}
    // Only the held lease can retain these owned post-transform vertices. The
    // old GL state remains installed until flush, including across CPU-only
    // setters. No queue survives VM unlock, upload, LFB, finish or publication.
    bool flushBatch(){return materializeQueue() && flushVertices();}
private:
    bool flushVertices(){
        if(batch.empty())return true;
        cost::Current category(batchCategory);
        cost::Sample attributed(cost::Submit);
        if(!device.token() || programContext!=device.token() || !applied || !device.onOwnerThread()){
            std::fputs("[glide3-batch-error] lost owner/state with pending vertices\n",stderr);return false;
        }
        diagnostics::Scope measured(diagnostics::VertexSubmit);
        observeGraphics(appliedState,batchCategory,unsigned(batch.size()));
        const bool timedSubmit=final_perf::active&final_perf::Profile;
        const auto uploadStart=timedSubmit ? emscripten_get_now() : 0.;
        glBufferData(GL_ARRAY_BUFFER,batch.size()*sizeof(GPUVertex),batch.data(),GL_STREAM_DRAW);
        const auto drawStart=timedSubmit ? emscripten_get_now() : 0.;
        glDrawArrays(GL_TRIANGLES,0,GLsizei(batch.size()));
        if(timedSubmit) {
            final_perf::counts.upload+=drawStart-uploadStart;
            final_perf::counts.dispatch+=emscripten_get_now()-drawStart;
            final_perf::counts.uploadBytes+=batch.size()*sizeof(GPUVertex);
            ++final_perf::counts.submits;
        }
        cost::submitted(batchCategory,true);
        diagnostics::add(diagnostics::VertexTransfers);diagnostics::add(diagnostics::VertexBytes,batch.size()*sizeof(GPUVertex));
        diagnostics::add(diagnostics::BatchFlushes);diagnostics::add(diagnostics::BatchedTriangles,batch.size()/3);
        batch.clear();pendingDraw=true;return true;
    }
    // In aggregate mode, detect queued draw errors before publication, clear,
    // upload, LFB access or teardown. Detailed mode checks each primitive.
public:
    bool checkDrawErrors(const char* boundary) {
        if(!batch.empty() || !drawQueue.empty()){diagnostics::add(diagnostics::BatchBoundaries);if(!flushBatch())return false;}
        if(!pendingDraw)return true;
        if(!device.token() || (programContext && programContext!=device.token())){
            uniforms.invalidate();std::fprintf(stderr,"[glide3-draw-error] boundary=%s context invalidated with pending drawing\n",boundary);return false;
        }
        const auto error=glGetError();
        if(error!=GL_NO_ERROR){
            std::fprintf(stderr,"[glide3-draw-error] boundary=%s error=0x%x lastPrimitive=%s serial=%llu revision=%llu source=%u (window since preceding checkpoint, not exact offending draw)\n",boundary,error,lastLine?"line":"triangle",(unsigned long long)drawSerial,(unsigned long long)lastRevision,lastSource);return false;
        }
        pendingDraw=false;return true;
    }
    void clear() {
        if(!checkDrawErrors("pipeline retirement"))std::abort();
        applied=false;
        if(device.token() && (!programContext || programContext==device.token()) && device.bindTarget(1)) {
            glUseProgram(0);glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,0);
            bool retired=true;
            for(const auto& item:textures) {glDeleteTextures(1,&item.second.object);retired=retired && !glIsTexture(item.second.object);}
            if(program) {glDeleteProgram(program);retired=retired && !glIsProgram(program);}
            if(vao) {glDeleteVertexArrays(1,&vao);retired=retired && !glIsVertexArray(vao);}
            if(vbo) {glDeleteBuffers(1,&vbo);retired=retired && !glIsBuffer(vbo);}
            std::fprintf(stderr,"[glide3-resource-retire] textures=%zu objectsDeleted=%u error=0x%x\n",textures.size(),unsigned(retired),glGetError());
        }
        uniforms.invalidate();programContext=0;pendingDraw=false;
        if(graphics_audit::enabled){graphics_audit::bank.retired+=textures.size();++graphics_audit::bank.resourceEpoch;}
        textures.clear();source.reset();program=0;vao=0;vbo=0;arena.clear();
    }
    bool upload(uint32_t start,int lod,const std::vector<uint16_t>& pixels,int format=10) {
        auto reject=[&](const char* reason){if(graphics_audit::enabled)++graphics_audit::bank.uploadFailures;uploadError=reason;return false;};
        if(!checkDrawErrors("texture upload"))return reject("prior draw error; no upload executed");
        applied=false;
        if(!supportedTextureFormat(format))return reject("texture format not implemented");
        if(lod<0 || lod>TextureArena::MaxLod)return reject("LOD outside implemented range0..9");
        const int size=1<<lod;
        if(size>device.maxTexture)return reject("texture exceeds device limit");
        if(!device.bindTarget(1))return reject("no live owned context/target");
        if(pixels.size()!=size_t(size*size))return reject("pixel count does not match square level");
        const auto required=TextureArena::bytes(lod,lod,0,format);
        if(start%TextureArena::Alignment)return reject("unaligned TMU start");
        if(uint64_t(start)+*required>arena.budget())return reject("upload exceeds virtual TMU interval");
        auto candidate=arena;
        auto previous=textures.find(start);
        // Glide addresses are mutable TMU storage, not exclusive allocations
        // owned by this backend. Native treset rewinds its own allocator and
        // later full uploads can legally cover differently-sized old views.
        const auto replaced=candidate.overlaps(start,*required);
        for(auto address:replaced)candidate.release(address);
        if(!candidate.reserve(start,*required))return reject("invalid TMU interval after view invalidation");
        GLuint object=0;glGenTextures(1,&object);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,object);
        // Packed two-byte rows can be odd-width (LOD0); never inherit a host
        // unpack alignment. These arrays are owned until synchronous upload.
        GLint alignment=0;glGetIntegerv(GL_UNPACK_ALIGNMENT,&alignment);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        if(format==12) {
            std::vector<uint16_t> rgba;rgba.reserve(pixels.size());
            for(auto pixel:pixels)rgba.push_back(argb4444ToRGBA4444(pixel));
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA4,size,size,0,GL_RGBA,GL_UNSIGNED_SHORT_4_4_4_4,rgba.data());
        } else if(format==11) {
            std::vector<uint16_t> rgba;rgba.reserve(pixels.size());
            for(auto pixel:pixels)rgba.push_back(argb1555ToRGBA5551(pixel));
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB5_A1,size,size,0,GL_RGBA,GL_UNSIGNED_SHORT_5_5_5_1,rgba.data());
        } else {
            std::vector<uint8_t> rgba;rgba.reserve(pixels.size()*4);
            for(auto pixel:pixels){const auto color=decode565(pixel);rgba.insert(rgba.end(),color.begin(),color.end());}
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT,alignment);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_BASE_LEVEL,0);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,0);
        const auto error=glGetError();
        if(error!=GL_NO_ERROR) {glDeleteTextures(1,&object);std::fprintf(stderr,"[glide3-upload-GL-error] code=0x%x start=%u edge=%d format=%d previousRetained=1\n",error,start,size,format);return reject("GPU texture allocation/upload failed");}
        const bool sameSelected=source && *source==start && previous!=textures.end() && previous->second.lod==lod && previous->second.format==format;
        bool invalidatedSelection=false;
        for(auto address:replaced){
            auto old=textures.find(address);
            if(old==textures.end())continue;
            static unsigned reuseReports=0;
            if(address!=start && (reuseReports++<4 || diagnostics::verbose))std::fprintf(stderr,"[glide3-tmu-reuse] write=0x%x..0x%x evictsView=0x%x..0x%x oldLOD=%d oldFormat=%d newLOD=%d newFormat=%d\n",start,start+*required,address,address+old->second.reserved,old->second.lod,old->second.format,lod,format);
            invalidatedSelection=invalidatedSelection || (source && *source==address);
            glDeleteTextures(1,&old->second.object);textures.erase(old);
        }
        if(invalidatedSelection && !sameSelected)source.reset();
        textures[start]={object,lod,size,size,format,*required};arena=std::move(candidate);uploadError="none";
#if defined(NFS_GLIDE3_GAME_PREVIEW) || defined(GLIDE3_GRAPHICS_AUDIT_PROBE)
        auto& metadata=textures[start];metadata.alphaMin=255;metadata.alphaMax=0;
        for(const auto pixel:pixels){const unsigned alpha=format==12?(pixel>>12)*17:format==11?(pixel>>15)*255:255;
            metadata.alphaMin=std::min(metadata.alphaMin,alpha);metadata.alphaMax=std::max(metadata.alphaMax,alpha);}
        if(graphics_audit::enabled)graphics_audit::bank.upload(device.token(),start,object,size,format,lod,metadata.alphaMin,metadata.alphaMax);
#endif
        diagnostics::add(diagnostics::UploadBytes,pixels.size()*2);
        if(diagnostics::report(diagnostics::Uploads))std::fprintf(stderr,"[glide3-upload] TMU0 start=%u square=%d format=%d hostBytes=%zu reserved=%u replacedViews=%zu ownedCopy=1 mipLevels=1\n",start,size,format,pixels.size()*2,*required,replaced.size());return true;
    }
    const char* lastUploadError() const {return uploadError;}
    const char* lastBindingError() const {return bindingError;}
    bool bind(uint32_t start,const TexInfo& info) {
        auto reject=[&](const char* reason){if(graphics_audit::enabled)++graphics_audit::bank.bindFailures;bindingError=reason;return false;};
        auto it=textures.find(start);
        if(info.small!=info.large)return reject("mip chain not implemented");
        if(info.aspect)return reject("nonsquare view not implemented");
        if(!supportedTextureFormat(info.format))return reject("texture format not implemented");
        if(it==textures.end())return reject("no resident full upload at requested TMU start (absent or overwritten view)");
        if(it->second.lod!=info.large)return reject("requested LOD differs from resident upload");
        if(it->second.format!=info.format)return reject("requested format differs from resident upload");
        diagnostics::add(source && *source==start?diagnostics::SourceReuses:diagnostics::SourceChanges);
        if(source!=start && !materializeQueue())return reject("pending packed draw failed");
        source=start;bindingError="none";return true;
    }
    size_t textureCount() const {return textures.size();}
    bool clearBuffer(const DrawState& state,uint32_t color,uint8_t alpha,uint32_t depth) {
        if(!checkDrawErrors("buffer clear"))return false;
        applied=false;
        diagnostics::add(diagnostics::Clears);
        if(!state.renderBuffer || !state.clip || !state.depthWrite || !state.depthMode || depth>65535 || !device.bindTarget(*state.renderBuffer))return false;
        diagnostics::add(*state.renderBuffer?diagnostics::ClearBack:diagnostics::ClearFront);
        const auto clip=*state.clip;
        if(clip[2]>uint32_t(device.width()) || clip[3]>uint32_t(device.height()))return false;
        glEnable(GL_SCISSOR_TEST);glScissor(clip[0],device.height()-clip[3],clip[2]-clip[0],clip[3]-clip[1]);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(*state.depthWrite?GL_TRUE:GL_FALSE);
        if(!state.dither)return false;
        if(*ditherEnabled(*state.dither))glEnable(GL_DITHER);else glDisable(GL_DITHER);
        glClearColor(float((color>>16)&255)/255,float((color>>8)&255)/255,float(color&255)/255,float(alpha)/255);
        const bool trace=diagnostics::clearTrace && program && !clearTraceDone && ++menuClearCount>=3;
        std::vector<uint8_t> beforeClear;
        if(trace && !device.readSurface(*state.renderBuffer,beforeClear))return false;
        glClearDepthf(float(depth)/65536);glClear(GL_COLOR_BUFFER_BIT|(device.hasDepth() && *state.depthMode && *state.depthWrite?GL_DEPTH_BUFFER_BIT:0));
        if(glGetError()!=GL_NO_ERROR)return false;
        // One explicit diagnostic answers whether old color pixels survive a
        // real menu clear. Never enabled during performance measurement.
        if(trace){
            clearTraceDone=true;GLint target=0,box[4]{},viewport[4]{};GLboolean mask[4]{},zmask=0;
            glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);glGetIntegerv(GL_SCISSOR_BOX,box);glGetIntegerv(GL_VIEWPORT,viewport);
            glGetBooleanv(GL_COLOR_WRITEMASK,mask);glGetBooleanv(GL_DEPTH_WRITEMASK,&zmask);
            std::vector<uint8_t> pixels;const bool read=device.readSurface(*state.renderBuffer,pixels);
            const std::array<uint8_t,4> expected{uint8_t(color>>16),uint8_t(color>>8),uint8_t(color),alpha};size_t different=0,beforeDifferent=0;
            for(size_t i=0;i<beforeClear.size();i+=4){bool differs=false;for(unsigned c=0;c<4;++c)differs=differs || std::abs(int(beforeClear[i+c])-expected[c])>1;beforeDifferent+=differs;}
            if(read)for(size_t i=0;i<pixels.size();i+=4){bool differs=false;for(unsigned c=0;c<4;++c)differs=differs || std::abs(int(pixels[i+c])-expected[c])>1;different+=differs;}
            std::fprintf(stderr,"[menu-clear-proof] oneShot=1 buffer=%d FBO=%d requestedClip=%u,%u,%u,%u actualScissor=%d,%d,%d,%d viewport=%d,%d,%d,%d colorMask=%u%u%u%u depthMask=%u expectedRGBA=%u,%u,%u,%u read=%u pixels=%zu beforeDifferent=%zu afterDifferent=%zu (whole reused target, not sample; diagnostic sync, excluded from timing)\n",*state.renderBuffer,target,clip[0],clip[1],clip[2],clip[3],box[0],box[1],box[2],box[3],viewport[0],viewport[1],viewport[2],viewport[3],mask[0],mask[1],mask[2],mask[3],zmask,expected[0],expected[1],expected[2],expected[3],unsigned(read),pixels.size()/4,beforeDifferent,different);
            if(!read || glGetError()!=GL_NO_ERROR)return false;
            device.publicationProof=true;
        }
        return true;
    }
#include "queue_api.inc"
    bool draw(const DrawState& state,const std::array<GPUVertex,3>& triangle) {return submit(state,triangle,false);}
    bool line(const DrawState& state,GPUVertex a,GPUVertex b) {
        if(!state.ready())return false;
        for(auto* vertex:{&a,&b}) {
            const auto z=referenceLineDepth(*state.depthMode,vertex->z,vertex->q,vertex->y);
            if(!z)return false;vertex->z=*z;
        }
        if(a.x==b.x && a.y==b.y){diagnostics::add(diagnostics::Lines);return true;}
        const auto strip=lineStrip(a,b);
        return submit(state,strip,true);
    }
    template<size_t N> bool submit(const DrawState& state,const std::array<GPUVertex,N>& triangle,bool line) {
        if(!materializeQueue())return false;
        cost::Sample attributed(cost::Prepare);
        cost::primitive(line,N);
#ifdef GLIDE3_DRAW_TIMING_AB
        draw_timing::Scope measured;
#else
        diagnostics::Scope measured(diagnostics::Draw);
#endif
        const bool report=diagnostics::report(line?diagnostics::Lines:diagnostics::Triangles);
        // Decode/map/cull each original primitive, then retain only owned GPU
        // vertices while state/resource/owner are unchanged. Never reorder.
        auto snapshot=state;
        snapshot.fogData.level=win32::webFogLevel();
        if(!snapshot.ready() || !setup())return false;
        diagnostics::add(*snapshot.renderBuffer?diagnostics::DrawBack:diagnostics::DrawFront);
        if(*snapshot.depthMode)diagnostics::add(diagnostics::DepthDraws);
        if(*snapshot.blend!=std::array<uint32_t,4>{4,0,4,0})diagnostics::add(diagnostics::BlendDraws);
        const bool textured=*snapshot.colorCombine || *snapshot.alphaCombine;
        if(textured && (!source || !textures.count(*source)))return false;
        if(*snapshot.depthMode && !device.hasDepth())return false;
        auto submitted=triangle;
        if(!line && *snapshot.depthMode==2)wState.triangle(triangle[0].q,triangle[1].q,triangle[2].q);
        for(auto& vertex:submitted) {
            if(line)continue; // endpoint depth mapped before the half-pixel expansion
            const auto z=referenceDepth(*snapshot.depthMode,vertex.z,vertex.q,vertex.y,wState.scale);
            if(!z)return false;vertex.z=*z;
        }
        const auto& a=triangle[0];const auto& b=triangle[1];const auto& c=triangle[2];
        const double area=(double(a.x)-b.x)*(double(b.y)-c.y)-(double(b.x)-c.x)*(double(a.y)-b.y);
        const bool culled=!line && (area==0 || (*snapshot.cull==1 && area<0) || (*snapshot.cull==2 && area>0));
#if defined(NFS_GLIDE3_GAME_PREVIEW) || defined(GLIDE3_FRAME_CAPTURE_TEST)
        const bool capturing=frame_capture::recording();
        if(capturing)frame_capture::attempt(submitted,snapshot,source.value_or(0),culled);
#endif
#ifdef NFS_GLIDE3_GAME_PREVIEW
        if(!line && glide3_race::needsWitness()) {
            const auto* metadata=source?&textures.at(*source):nullptr;
            glide3_race::witness(snapshot,triangle.data(),N,source.value_or(0),metadata?metadata->format:0,
                metadata?metadata->alphaMin:255,metadata?metadata->alphaMax:255,wState.scale,culled);
        }
#endif
        if(culled)return true;
        const GLuint textureObject=source?textures.at(*source).object:0;
        const bool reuse=(nativeScope || serializedLease) && applied && appliedState.sameGPUState(snapshot) && appliedTexture==textureObject;
        if(!reuse) {
        if(!batch.empty()){diagnostics::add(diagnostics::BatchStateBreaks);if(!flushBatch())return false;}
        diagnostics::add(diagnostics::StateApplications);
        const auto delta=StateDelta::between(diagnostics::deltaState && (nativeScope || serializedLease) && applied,appliedState,snapshot,appliedTexture,textureObject);
        diagnostics::add(delta.full?diagnostics::FullStateApplications:diagnostics::DeltaStateApplications);
        if(delta.target && !device.bindTarget(*snapshot.renderBuffer))return false;
        if(delta.full){glDisable(GL_CULL_FACE);glEnable(GL_SCISSOR_TEST);} // CPU signed-area culling unchanged
        const auto clip=*snapshot.clip;
        if(clip[2]>uint32_t(device.width()) || clip[3]>uint32_t(device.height()))return false;
        if(delta.clip)glScissor(clip[0],device.height()-clip[3],clip[2]-clip[0],clip[3]-clip[1]);
        if(delta.depthMode){if(*snapshot.depthMode)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);}
        if(delta.depthFunction)glDepthFunc(comparison(*snapshot.depthFunc));
        if(delta.depthWrite)glDepthMask(*snapshot.depthWrite?GL_TRUE:GL_FALSE);
        const auto blend=*snapshot.blend;
        if(delta.full){glEnable(GL_BLEND);glBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD);}
        if(delta.blend)glBlendFuncSeparate(blendFactor(blend[0]),blendFactor(blend[1]),blendFactor(blend[2]),blendFactor(blend[3]));
        if(delta.dither){if(*ditherEnabled(*snapshot.dither))glEnable(GL_DITHER);else glDisable(GL_DITHER);}
        if(delta.full){
            glDisable(GL_POLYGON_OFFSET_FILL);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
            glUseProgram(program);glUniform2f(uniforms[ProgramUniforms::Viewport],float(device.width()),float(device.height()));
        }
        if(delta.combine)glUniform2i(uniforms[ProgramUniforms::Combine],*snapshot.colorCombine,*snapshot.alphaCombine);
        if(delta.alphaFunction)glUniform1i(uniforms[ProgramUniforms::AlphaFunction],*snapshot.alphaFunc);
        if(delta.alphaReference)glUniform1f(uniforms[ProgramUniforms::AlphaReference],float(snapshot.alphaRef.value_or(0))/255);
        const auto& fog=snapshot.fogData;
        if(delta.fogEnabled)glUniform1i(uniforms[ProgramUniforms::FogEnabled],fog.mode==2 && fog.tableLoaded);
        if(delta.fogTable){std::array<float,64> table;for(size_t i=0;i<table.size();++i)table[i]=float(fog.table[i])/255;
            glUniform1fv(uniforms[ProgramUniforms::FogTable],64,table.data());}
        if(delta.fogColor){const auto rgb=fog.rgb();glUniform3f(uniforms[ProgramUniforms::FogColor],rgb[0],rgb[1],rgb[2]);}
        if(delta.fogLevel)glUniform1i(uniforms[ProgramUniforms::FogLevel],int(fog.level));
        if(fog.mode==2 && fog.tableLoaded && fogReports++<8)
            std::fprintf(stderr,"[glide3-fog-draw] formulaVersion=3 level=%s hash=0x%08x color=0x%08x q=%g,%g,%g factorsCPU=%g,%g,%g source=gl_FragCoord.w alphaUnchanged=1\n",win32::fogLevelName(fog.level),fog.tableHash(),fog.color,triangle[0].q,triangle[1].q,triangle[2].q,fog.factor(triangle[0].q),fog.factor(triangle[1].q),fog.factor(triangle[2].q));
        // TMU0 is the only supported unit. A non-full delta is valid only in
        // an uninterrupted native scope/serialized lease. Every external GL
        // user retires that lease; begin/end/clear invalidate applied state.
        // Upload/cleanup explicitly select TMU0 too. No unit guarantee survives
        // a full establishment, context recreation, VM yield or host interop.
        if(delta.texture && (delta.full || !diagnostics::textureUnitReuse))glActiveTexture(GL_TEXTURE0);
        if(source) {
            auto& texture=textures.at(*source);
            if(delta.texture)glBindTexture(GL_TEXTURE_2D,texture.object);
            const bool cacheSampling=diagnostics::samplerReuse && diagnostics::deltaState && (nativeScope || serializedLease);
            const auto parameters=cacheSampling?texture.sampling.changes(samplingEpoch,*snapshot.filter,*snapshot.clampS,*snapshot.clampT):SamplingChanges{delta.filter,delta.clampS,delta.clampT};
            if(parameters.filter){glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,*snapshot.filter?GL_LINEAR:GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,*snapshot.filter?GL_LINEAR:GL_NEAREST);}
            if(parameters.s)glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,*snapshot.clampS?GL_CLAMP_TO_EDGE:GL_REPEAT);
            if(parameters.t)glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,*snapshot.clampT?GL_CLAMP_TO_EDGE:GL_REPEAT);
            diagnostics::add(diagnostics::SamplerWrites,parameters.calls());
            if(cacheSampling){
                const unsigned baseline=SamplingChanges{delta.filter,delta.clampS,delta.clampT}.calls();
                // A per-object mismatch is permitted to demand MORE calls than
                // last-draw delta state; never count unsigned underflow as reuse.
                diagnostics::add(diagnostics::SamplerReuses,baseline>parameters.calls()?baseline-parameters.calls():0);
                texture.sampling.commit(samplingEpoch,*snapshot.filter,*snapshot.clampS,*snapshot.clampT);
            }else texture.sampling.invalidate();
        } else if(delta.texture)glBindTexture(GL_TEXTURE_2D,0);
        if(delta.full){glUniform1i(uniforms[ProgramUniforms::Texture],0);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);}
        applied=true;appliedState=snapshot;appliedTexture=textureObject;
        } else diagnostics::add(diagnostics::StateReuses);
        bool canBatch=!line && serializedLease && diagnostics::batching && !diagnostics::primitiveChecks && !diagnostics::verbose;
#if defined(NFS_GLIDE3_GAME_PREVIEW) || defined(GLIDE3_FRAME_CAPTURE_TEST)
        // Opt-in capture must retain native call/primitive metadata at each
        // actual GL draw, including discovery and pending GPU query phases.
        canBatch=canBatch && frame_capture::phase.load(std::memory_order_relaxed)==0;
#endif
        if(!canBatch && !flushBatch())return false;
        if(canBatch){
            if(!batch.fits(3)){diagnostics::add(diagnostics::BatchCapacityBreaks);if(!flushBatch())return false;}
            batchCategory=batch.empty()?cost::current:cost::merge(batchCategory,cost::current);
            if constexpr(N==3){NFS2_ASSERT(batch.append(submitted));}
        }else{
        cost::Sample attributedSubmit(cost::Submit);
        diagnostics::Scope transfer(diagnostics::VertexSubmit);
#if defined(NFS_GLIDE3_GAME_PREVIEW) || defined(GLIDE3_FRAME_CAPTURE_TEST)
        if(capturing){const auto packet=frame_capture::packet(submitted,snapshot,source.value_or(0));glBufferData(GL_ARRAY_BUFFER,sizeof(packet),&packet,GL_STREAM_DRAW);}
        else
#endif
        glBufferData(GL_ARRAY_BUFFER,sizeof(submitted),submitted.data(),GL_STREAM_DRAW);
        glDrawArrays(line?GL_TRIANGLE_STRIP:GL_TRIANGLES,0,N);
        observeGraphics(snapshot,cost::current,N);
        cost::submitted(cost::current,false);
        diagnostics::add(diagnostics::VertexTransfers);diagnostics::add(diagnostics::VertexBytes,sizeof(submitted));
        pendingDraw=true;
        }
        ++drawSerial;lastRevision=snapshot.revision;lastSource=source.value_or(0);lastLine=line;
        lastAcceptedRevision=state.revision;lastAcceptedSource=source;
        if((diagnostics::primitiveChecks || diagnostics::verbose) && !checkDrawErrors("primitive"))return false;
        if(report)std::fprintf(stderr,"[glide3-draw] primitive=%s revision=%llu extent=%u source=%u texture=%u combine=%d/%d depth=%d compare=%d cull=%d check=%s\n",line?"line-strip":"triangle",(unsigned long long)snapshot.revision,snapshot.vertexBytes(),source.value_or(0),unsigned(textured),*snapshot.colorCombine,*snapshot.alphaCombine,*snapshot.depthMode,*snapshot.depthFunc,*snapshot.cull,(diagnostics::primitiveChecks||diagnostics::verbose)?"primitive":"deferred-to-boundary");
        return true;
    }
};
}
