#ifndef LIB_GLIDERENDERER_H_
#define LIB_GLIDERENDERER_H_

#include <lib/winapp.h>
#include <lib/glidefog.h>
#include <lib/glidetexturetrace.h>
#include <lib/glidetexture.h>
#include <winapi/types.h>

namespace win32
{

class Renderer;
class GlideTMU;

enum TextureFormat
{
    TF_RGB_565,
    TF_ARGB_1555,
    TF_ARGB_4444,
};

enum AlphaBlend
{
    AB_1mSrcAlpha,
    AB_1
};

// Read-only evidence of requested states; this does not claim their support.
enum class GlideObservedState {Filter,Clamp,Mipmap,LodBias,ClipMin,ClipMax,Cull,
    AlphaReference,AlphaFunction,ChromaMode,UploadMask,SourceMask};

static const x86::reg32 RENDERER_NUM_TMU    = 2;

struct GrTmuVertex
{
    float  sow;
    float  tow;
    float  oow;
};

struct GrVertex
{
    float x, y, z;
    float r, g, b;
    float ooz;
    float a;
    float oow;
    GrTmuVertex  tmuvtx[RENDERER_NUM_TMU];
};

struct GlVertex;

struct DrawCall
{
    x86::reg32 lastTriangle;
    bool zTest;
    bool zBuffer;
    bool alphaBlend;
    GlideFog fog;
};

inline void appendGlideDrawCall(std::vector<DrawCall>& calls,const DrawCall& next)
{
    // State setup (e.g. mode before table upload) may contain no triangles.
    if (!next.lastTriangle || (!calls.empty() && calls.back().lastTriangle==next.lastTriangle)) return;
    calls.push_back(next);
}

class GlideRenderer: public GenericResource
{
public:
    GlideRenderer(Renderer* renderer, x86::reg32 colorFormat=0);
    ~GlideRenderer();

    void clear(x86::reg32 color);
    void swap();
    void render(x86::reg32 buffer);
    x86::reg32 textureMemStart(x86::reg32 tmu);
    x86::reg32 textureMemEnd(x86::reg32 tmu);
    x86::reg32 getTextureMemSize(x86::reg32 tmu, x86::reg32 largeMipmapSize, TextureFormat format);
    void setZWrite(bool enable);
    void setZTest(bool enable);
    void setAlphaBlendDst(AlphaBlend method);
    void setColorFactor(float colorFactor);
    void setAlphaFactor(float alphaFactor);
    void setTextureClamp(x86::reg32 s,x86::reg32 t);
    void setFogMode(x86::reg32 mode);
    void setFogColor(x86::reg32 color);
    void setFogTable(const uint8_t* table,x86::reg32 guestSource=0);
    void setTexture(x86::reg32 tmu, x86::reg32 address);
    void setTextureData(x86::reg32 tmu, x86::reg32 address, const void* data,
                        x86::reg32 largeMipmap, x86::reg32 smallMimmap, TextureFormat format,
                        x86::reg32 guestSource=0,x86::reg32 caller=0);
    void observeTextureState(GlideObservedState state,x86::reg32 a,x86::reg32 b,x86::reg32 caller);
    void drawTriangle(const GrVertex* a, const GrVertex* b, const GrVertex* c);
    
private:
    void compileShaders();
    void flush();
    void ensureTarget();
    void changeFog(const GlideFog& next, const char* event);
    void reportFogBatch(const DrawCall& call,x86::reg32 first);

private:
    Renderer*               m_renderer;
    unsigned int            m_depthBuffer;
    unsigned int            m_framebuffer;
    x86::reg32              m_targetWidth = 0, m_targetHeight = 0;
    unsigned int            m_targetTexture = 0;
    bool                    m_reportDraw = true;
    GlVertex*               m_vertices;
    x86::reg32              m_vertexCount;
    std::vector<DrawCall>   m_drawCalls;
    unsigned int            m_vertexBuffer;
    unsigned int            m_vertexArray;
    unsigned int            m_shaderProgram;
    unsigned int            m_atlas;
    int                     m_attributes[5];
    int                     m_transform;
    int                     m_fogMode, m_fogColor, m_fogTable, m_fogLevel;
    GlideFog                m_fog;
    GlideTextureAddress     m_textureAddress;
    x86::reg32              m_colorFormat;
    unsigned                m_fogReports=0;
    bool                    m_reportFogDraw=true;
    std::vector<std::array<uint8_t,64>> m_reportedFogTables;
    std::vector<GlideFog>    m_reportedFogBatches;
    unsigned                m_textureUploads=0,m_textureReplacementReports=0,m_textureBindings=0;
    [[maybe_unused]] unsigned m_textureInspections=0; // Retain class layout with optional tracing disabled.
    std::vector<std::array<x86::reg32,3>> m_observedTextureStates;
    WallCapture m_wallCapture;
    [[maybe_unused]] unsigned m_wallRequest=0,m_wallFrame=0;
    unsigned m_traceTextureAddress=0;
    unsigned m_requestedClampS=UINT32_MAX,m_requestedClampT=UINT32_MAX;
    unsigned m_requestedMip=UINT32_MAX,m_requestedLodBlend=UINT32_MAX;
    //int                     m_textureBind;
    x86::reg32              m_textureOffsetX;
    x86::reg32              m_textureOffsetY;
    x86::reg32              m_textureOffsetW;
    float                   m_colorFactor;
    float                   m_alphaFactor;
    bool                    m_zBuffer;
    bool                    m_zTest;
    bool                    m_alphaBlend;
    GlideTMU*               m_tmus[2];
};

}

#endif
