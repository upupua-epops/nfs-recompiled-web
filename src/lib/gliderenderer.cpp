#include <lib/webperformance.h>
#include <lib/gliderenderer.h>
#include <lib/renderer.h>
#include <lib/glidetmu.h>
#include <lib/glidetexture.h>
#include <lib/webfog.h>
#include <cstddef>
#include <cstdio>
#include <SDL3/SDL.h>
#ifdef __EMSCRIPTEN__
#include <GLES3/gl3.h>
#include <lib/webglperformance.h>
#define NFS_SHADER_VERSION "#version 300 es\nprecision highp float;\nprecision highp int;\n"
#else
#include <SDL3/SDL_opengl.h>
#define NFS_SHADER_VERSION "#version 400\n"
#endif

namespace win32
{

#ifndef __EMSCRIPTEN__
static PFNGLBLENDFUNCSEPARATEPROC glBlendFuncSeparate;
static PFNGLATTACHSHADERPROC glAttachShader;
static PFNGLCOMPILESHADERPROC glCompileShader;
static PFNGLCREATEPROGRAMPROC glCreateProgram;
static PFNGLCREATESHADERPROC glCreateShader;
static PFNGLGETSHADERIVPROC glGetShaderiv;
static PFNGLGETPROGRAMIVPROC glGetProgramiv;
static PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog;
static PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
static PFNGLLINKPROGRAMPROC glLinkProgram;
static PFNGLSHADERSOURCEPROC glShaderSource;
static PFNGLUSEPROGRAMPROC glUseProgram;
static PFNGLGETATTRIBLOCATIONPROC glGetAttribLocation;
static PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer;
static PFNGLGENVERTEXARRAYSPROC glGenVertexArrays;
static PFNGLBINDVERTEXARRAYPROC glBindVertexArray;
static PFNGLBUFFERDATAPROC glBufferData;
static PFNGLGENBUFFERSPROC glGenBuffers;
static PFNGLBINDBUFFERPROC glBindBuffer;
static PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray;
static PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
static PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv;
static PFNGLUNIFORM1IPROC glUniform1i;
static PFNGLUNIFORM1FVPROC glUniform1fv;
static PFNGLUNIFORM3FVPROC glUniform3fv;
static PFNGLACTIVETEXTUREPROC glActiveTexture;
static PFNGLTEXSTORAGE2DPROC glTexStorage2D;
static PFNGLGENFRAMEBUFFERSPROC glGenFramebuffers;
static PFNGLDELETEFRAMEBUFFERSPROC glDeleteFramebuffers;
static PFNGLBINDFRAMEBUFFERPROC glBindFramebuffer;
static PFNGLFRAMEBUFFERTEXTURE2DPROC glFramebufferTexture2D;
static PFNGLFRAMEBUFFERRENDERBUFFERPROC glFramebufferRenderbuffer;
static PFNGLGENRENDERBUFFERSPROC glGenRenderbuffers;
static PFNGLDELETERENDERBUFFERSPROC glDeleteRenderbuffers;
static PFNGLBINDRENDERBUFFERPROC glBindRenderbuffer;
static PFNGLRENDERBUFFERSTORAGEPROC glRenderbufferStorage;
static PFNGLDRAWBUFFERSPROC glDrawBuffers;
static PFNGLDELETEBUFFERSPROC glDeleteBuffers;
static PFNGLDELETEVERTEXARRAYSPROC glDeleteVertexArrays;
static PFNGLDELETEPROGRAMPROC glDeleteProgram;
static PFNGLCHECKFRAMEBUFFERSTATUSPROC glCheckFramebufferStatus;
static PFNGLGETRENDERBUFFERPARAMETERIVPROC glGetRenderbufferParameteriv;
#endif

static const char g_glVertexShader[] = ""
NFS_SHADER_VERSION
"in vec3 g_position;"
"in vec4 g_color;"
"in vec2 g_texCoord;"
"in vec4 g_combine;"
"in vec4 g_atlasInfo;"
"out vec3 v_texCoord;"
"out vec4 v_color;"
"flat out vec4 v_combine;"
"flat out vec4 v_atlasInfo;"
"uniform mat4 u_transform;"
"void main()"
"{"
"    v_texCoord = vec3(g_texCoord.st, g_combine.q);"
"    v_combine = g_combine;"
"    v_color = g_color;"
"    v_atlasInfo = g_atlasInfo;"
"    gl_Position = u_transform * vec4(g_position, 1.0);"
"}";

static const char g_glFragmentShader[] =
NFS_SHADER_VERSION
"in vec3 v_texCoord;"
"in vec4 v_color;"
"flat in vec4 v_combine;"
"flat in vec4 v_atlasInfo;"
"layout (location=0) out vec4 o_color;"
"uniform sampler2D u_texture;"
"uniform int u_fogMode;"
"uniform int u_fogLevel;"
"uniform vec3 u_fogColor;"
"uniform float u_fogTable[64];"
NFS_FOG_POSITION_GLSL
NFS_FOG_LEVEL_GLSL
NFS_TEXTURE_SAMPLING_GLSL
""
"vec4 getColor(vec2 index)"
"{"
"    vec2 wrapped = mod(index, vec2(v_atlasInfo.t));"
"    vec2 clamped = clamp(index, vec2(0.0), vec2(v_atlasInfo.t-1.0));"
"    int mask = int(v_combine.p);"
"    vec2 localIndex = vec2(textureAxisWrap(mask,0) ? wrapped.x : clamped.x,"
"                           textureAxisWrap(mask,1) ? wrapped.y : clamped.y);"
"    ivec2 atlasIndex = ivec2(v_atlasInfo.pq + localIndex);"
"    return texelFetch(u_texture, atlasIndex, 0);"
"}"
"void main()"
"{"
"    vec2 texelPos = (v_texCoord.st/v_texCoord.p)*v_atlasInfo.t/(256.0);"
"    vec2 first = vec2(textureFirst(texelPos.x), textureFirst(texelPos.y));"
"    vec2 weight = vec2(textureWeight(texelPos.x), textureWeight(texelPos.y));"
"    vec4 c1 = mix(getColor(first), getColor(first+vec2(1.0,0.0)), weight.x);"
"    vec4 c2 = mix(getColor(first+vec2(0.0,1.0)), getColor(first+vec2(1.0,1.0)), weight.x);"
"    vec4 textureColor = mix(c1, c2, weight.y);"
"    vec4 color = vec4(mix(v_color.rgb, v_color.rgb * textureColor.rgb, v_combine.s),"
"                      mix(v_color.a, v_color.a * textureColor.a, v_combine.t));"
"    if (color.a < 0.0625) discard;"
"    if (u_fogMode == 2 && u_fogLevel != 0) {"
"        float position = fogTablePosition(v_texCoord.p);"
"        int lo = int(floor(position));"
"        float opacity = mix(u_fogTable[lo], u_fogTable[min(lo+1,63)], fract(position));"
"        if (u_fogLevel != 1) opacity = fogLevelOpacity(opacity,u_fogLevel);"
"        color.rgb = mix(color.rgb, u_fogColor, opacity);"
"    }"
"    o_color = color;"
"}";

struct GlVertex
{
    float       x, y, z;
    x86::reg32  color;
    float       u, v;
    float       colorCombine, alphaCombine, texWrap, u2;
    float       atlasSize, width, offX, offY;
};
static_assert(sizeof(GrVertex)==60 && offsetof(GrVertex,oow)==32);
static_assert(sizeof(GlVertex)==56 && offsetof(GlVertex,colorCombine)==24 && offsetof(GlVertex,u2)==36);

static const x86::reg32 s_maxVertexCount = 32000;
static const x86::reg32 s_atlasSize = 2048;

GlideRenderer::GlideRenderer(Renderer* renderer, x86::reg32 colorFormat)
    :   m_renderer(renderer)
    ,   m_vertices(new GlVertex[s_maxVertexCount])
    ,   m_vertexCount(0)
    ,   m_colorFormat(colorFormat)
    ,   m_zBuffer(true)
    ,   m_zTest(true)
    ,   m_alphaBlend(true)
{
    m_tmus[0] = new GlideTMU(s_atlasSize);
    //m_tmus[1] = new GlideTMU(s_atlasSize);
    m_renderer->setCurrent();
#ifndef __EMSCRIPTEN__
    glBlendFuncSeparate = (PFNGLBLENDFUNCSEPARATEPROC)SDL_GL_GetProcAddress("glBlendFuncSeparate");
    NFS2_ASSERT(glBlendFuncSeparate);
    glAttachShader = (PFNGLATTACHSHADERPROC)SDL_GL_GetProcAddress("glAttachShader");
    NFS2_ASSERT(glAttachShader);
    glCompileShader = (PFNGLCOMPILESHADERPROC)SDL_GL_GetProcAddress("glCompileShader");
    NFS2_ASSERT(glCompileShader);
    glCreateProgram = (PFNGLCREATEPROGRAMPROC)SDL_GL_GetProcAddress("glCreateProgram");
    NFS2_ASSERT(glCreateProgram);
    glCreateShader = (PFNGLCREATESHADERPROC)SDL_GL_GetProcAddress("glCreateShader");
    NFS2_ASSERT(glCreateShader);
    glGetProgramiv = (PFNGLGETPROGRAMIVPROC)SDL_GL_GetProcAddress("glGetProgramiv");
    NFS2_ASSERT(glGetProgramiv);
    glGetShaderiv = (PFNGLGETSHADERIVPROC)SDL_GL_GetProcAddress("glGetShaderiv");
    NFS2_ASSERT(glGetShaderiv);
    glGetProgramInfoLog = (PFNGLGETPROGRAMINFOLOGPROC)SDL_GL_GetProcAddress("glGetProgramInfoLog");
    NFS2_ASSERT(glGetProgramInfoLog);
    glGetShaderInfoLog = (PFNGLGETSHADERINFOLOGPROC)SDL_GL_GetProcAddress("glGetShaderInfoLog");
    NFS2_ASSERT(glGetShaderInfoLog);
    glLinkProgram = (PFNGLLINKPROGRAMPROC)SDL_GL_GetProcAddress("glLinkProgram");
    NFS2_ASSERT(glLinkProgram);
    glShaderSource = (PFNGLSHADERSOURCEPROC)SDL_GL_GetProcAddress("glShaderSource");
    NFS2_ASSERT(glShaderSource);
    glUseProgram = (PFNGLUSEPROGRAMPROC)SDL_GL_GetProcAddress("glUseProgram");
    NFS2_ASSERT(glUseProgram);
    glGetAttribLocation = (PFNGLGETATTRIBLOCATIONPROC)SDL_GL_GetProcAddress("glGetAttribLocation");
    NFS2_ASSERT(glGetAttribLocation);
    glVertexAttribPointer = (PFNGLVERTEXATTRIBPOINTERPROC)SDL_GL_GetProcAddress("glVertexAttribPointer");
    NFS2_ASSERT(glVertexAttribPointer);
    glGenVertexArrays = (PFNGLGENVERTEXARRAYSPROC)SDL_GL_GetProcAddress("glGenVertexArrays");
    NFS2_ASSERT(glGenVertexArrays);
    glBindVertexArray = (PFNGLBINDVERTEXARRAYPROC)SDL_GL_GetProcAddress("glBindVertexArray");
    NFS2_ASSERT(glBindVertexArray);
    glGenBuffers = (PFNGLGENBUFFERSPROC)SDL_GL_GetProcAddress("glGenBuffers");
    NFS2_ASSERT(glGenBuffers);
    glBindBuffer = (PFNGLBINDBUFFERPROC)SDL_GL_GetProcAddress("glBindBuffer");
    NFS2_ASSERT(glBindBuffer);
    glBufferData = (PFNGLBUFFERDATAPROC)SDL_GL_GetProcAddress("glBufferData");
    NFS2_ASSERT(glBufferData);
    glEnableVertexAttribArray = (PFNGLENABLEVERTEXATTRIBARRAYPROC)SDL_GL_GetProcAddress("glEnableVertexAttribArray");
    NFS2_ASSERT(glEnableVertexAttribArray);
    glGetUniformLocation = (PFNGLGETUNIFORMLOCATIONPROC)SDL_GL_GetProcAddress("glGetUniformLocation");
    NFS2_ASSERT(glGetUniformLocation);
    glUniformMatrix4fv = (PFNGLUNIFORMMATRIX4FVPROC)SDL_GL_GetProcAddress("glUniformMatrix4fv");
    NFS2_ASSERT(glUniformMatrix4fv);
    glUniform1i = (PFNGLUNIFORM1IPROC)SDL_GL_GetProcAddress("glUniform1i");
    NFS2_ASSERT(glUniform1i);
    glUniform1fv = (PFNGLUNIFORM1FVPROC)SDL_GL_GetProcAddress("glUniform1fv");
    glUniform3fv = (PFNGLUNIFORM3FVPROC)SDL_GL_GetProcAddress("glUniform3fv");
    NFS2_ASSERT(glUniform1fv && glUniform3fv);
    glActiveTexture = (PFNGLACTIVETEXTUREPROC)SDL_GL_GetProcAddress("glActiveTexture");
    NFS2_ASSERT(glActiveTexture);
    glTexStorage2D = (PFNGLTEXSTORAGE2DPROC)SDL_GL_GetProcAddress("glTexStorage2D");
    NFS2_ASSERT(glTexStorage2D);
    glGenFramebuffers = (PFNGLGENFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glGenFramebuffers");
    NFS2_ASSERT(glGenFramebuffers);
    glDeleteFramebuffers = (PFNGLDELETEFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glDeleteFramebuffers");
    NFS2_ASSERT(glDeleteFramebuffers);
    glBindFramebuffer = (PFNGLBINDFRAMEBUFFERPROC)SDL_GL_GetProcAddress("glBindFramebuffer");
    NFS2_ASSERT(glBindFramebuffer);
    glFramebufferTexture2D = (PFNGLFRAMEBUFFERTEXTURE2DPROC)SDL_GL_GetProcAddress("glFramebufferTexture2D");
    NFS2_ASSERT(glFramebufferTexture2D);
    glFramebufferRenderbuffer = (PFNGLFRAMEBUFFERRENDERBUFFERPROC)SDL_GL_GetProcAddress("glFramebufferRenderbuffer");
    NFS2_ASSERT(glFramebufferRenderbuffer);
    glGenRenderbuffers = (PFNGLGENRENDERBUFFERSPROC)SDL_GL_GetProcAddress("glGenRenderbuffers");
    NFS2_ASSERT(glGenRenderbuffers);
    glDeleteRenderbuffers = (PFNGLDELETERENDERBUFFERSPROC)SDL_GL_GetProcAddress("glDeleteRenderbuffers");
    NFS2_ASSERT(glDeleteRenderbuffers);
    glBindRenderbuffer = (PFNGLBINDRENDERBUFFERPROC)SDL_GL_GetProcAddress("glBindRenderbuffer");
    NFS2_ASSERT(glBindRenderbuffer);
    glRenderbufferStorage = (PFNGLRENDERBUFFERSTORAGEPROC)SDL_GL_GetProcAddress("glRenderbufferStorage");
    NFS2_ASSERT(glRenderbufferStorage);
    glDrawBuffers = (PFNGLDRAWBUFFERSPROC)SDL_GL_GetProcAddress("glDrawBuffers");
    NFS2_ASSERT(glDrawBuffers);
    glDeleteBuffers = (PFNGLDELETEBUFFERSPROC)SDL_GL_GetProcAddress("glDeleteBuffers");
    glDeleteVertexArrays = (PFNGLDELETEVERTEXARRAYSPROC)SDL_GL_GetProcAddress("glDeleteVertexArrays");
    glDeleteProgram = (PFNGLDELETEPROGRAMPROC)SDL_GL_GetProcAddress("glDeleteProgram");
    glCheckFramebufferStatus = (PFNGLCHECKFRAMEBUFFERSTATUSPROC)SDL_GL_GetProcAddress("glCheckFramebufferStatus");
    glGetRenderbufferParameteriv = (PFNGLGETRENDERBUFFERPARAMETERIVPROC)SDL_GL_GetProcAddress("glGetRenderbufferParameteriv");
    NFS2_ASSERT(glDeleteBuffers && glDeleteVertexArrays && glDeleteProgram && glCheckFramebufferStatus && glGetRenderbufferParameteriv);
#endif

    compileShaders();
    glGenTextures(1, &m_atlas);
    glBindTexture(GL_TEXTURE_2D, m_atlas);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, s_atlasSize, s_atlasSize);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_BLEND);

    glGenVertexArrays(1, &m_vertexArray);
    glBindVertexArray(m_vertexArray);
    glGenBuffers(1, &m_vertexBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);

    glGenRenderbuffers(1, &m_depthBuffer);
    glGenFramebuffers(1, &m_framebuffer);
    ensureTarget();
    GLenum drawBuffers[1] = { GL_COLOR_ATTACHMENT0 };
    glDrawBuffers(1, drawBuffers);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    m_renderer->clearCurrent();
}

GlideRenderer::~GlideRenderer()
{
    m_renderer->setCurrent();
    delete[] m_vertices;
    delete m_tmus[0];
    glDeleteFramebuffers(1, &m_framebuffer);
    glDeleteRenderbuffers(1, &m_depthBuffer);
    glDeleteBuffers(1, &m_vertexBuffer);
    glDeleteVertexArrays(1, &m_vertexArray);
    glDeleteTextures(1, &m_atlas);
    glDeleteProgram(m_shaderProgram);
    m_renderer->clearCurrent();
}

void GlideRenderer::ensureTarget()
{
    if (m_targetWidth == m_renderer->m_width && m_targetHeight == m_renderer->m_height &&
        m_targetTexture == m_renderer->m_texture) return;
    glBindFramebuffer(GL_FRAMEBUFFER,m_framebuffer);
    glBindRenderbuffer(GL_RENDERBUFFER,m_depthBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT16,m_renderer->m_width,m_renderer->m_height);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,m_renderer->m_texture,0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,m_depthBuffer);
    const GLenum status=glCheckFramebufferStatus(GL_FRAMEBUFFER);
    GLint width=0,height=0;
    glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&width);
    glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_HEIGHT,&height);
    SDL_Log("[video] Glide target=%ux%u color=RGB565 depth=%dx%d/DEPTH16 framebuffer=%u completeness=0x%x",
        m_renderer->m_width,m_renderer->m_height,width,height,m_framebuffer,status);
    NFS2_ASSERT(status==GL_FRAMEBUFFER_COMPLETE && width==int(m_renderer->m_width) && height==int(m_renderer->m_height));
    m_targetWidth=m_renderer->m_width; m_targetHeight=m_renderer->m_height; m_targetTexture=m_renderer->m_texture;
    m_reportDraw=true;
}

void GlideRenderer::compileShaders()
{
    GLuint vertexShader, fragmentShader;
    const GLint vertexShaderLen = sizeof(g_glVertexShader) - 1;
    const GLint fragmentShaderLen = sizeof(g_glFragmentShader) - 1;
    const GLchar* vertexShaderSrc = g_glVertexShader;
    const GLchar* fragmentShaderSrc = g_glFragmentShader;
    GLint status = 0;

    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSrc, &vertexShaderLen);
    glCompileShader(vertexShader);

    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &status);
    if (!status)
    {
        GLint maxLen = 0;
        GLsizei len = 0;
        glGetShaderiv(vertexShader, GL_INFO_LOG_LENGTH, &maxLen);
        if (maxLen > 1)
        {
            GLchar *log = (GLchar *)malloc(maxLen);
            glGetShaderInfoLog(vertexShader, maxLen, &len, log);
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "%s", log);
            free(log);
        }
        NFS2_ASSERT(status);
    }
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSrc, &fragmentShaderLen);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &status);
    if (!status)
    {
        GLint maxLen = 0;
        GLsizei len = 0;
        glGetShaderiv(fragmentShader, GL_INFO_LOG_LENGTH, &maxLen);
        if (maxLen > 1)
        {
            GLchar *log = (GLchar *)malloc(maxLen);
            glGetShaderInfoLog(fragmentShader, maxLen, &len, log);
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "%s", log);
            free(log);
        }
        NFS2_ASSERT(status);
    }

    m_shaderProgram = glCreateProgram();
    glAttachShader(m_shaderProgram, vertexShader);
    glAttachShader(m_shaderProgram, fragmentShader);
    glLinkProgram(m_shaderProgram);

    glGetProgramiv(m_shaderProgram, GL_LINK_STATUS, &status);
    if (!status)
    {
        GLint maxLen = 0;
        GLsizei len = 0;
        glGetProgramiv(m_shaderProgram, GL_INFO_LOG_LENGTH, &maxLen);
        if (maxLen > 1)
        {
            GLchar *log = (GLchar *)malloc(maxLen);
            glGetProgramInfoLog(m_shaderProgram, maxLen, &len, log);
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "%s", log);
            free(log);
        }
        NFS2_ASSERT(status);
    }
    m_attributes[0] = glGetAttribLocation(m_shaderProgram, "g_position");
    m_attributes[1] = glGetAttribLocation(m_shaderProgram, "g_color");
    m_attributes[2] = glGetAttribLocation(m_shaderProgram, "g_texCoord");
    m_attributes[3] = glGetAttribLocation(m_shaderProgram, "g_combine");
    m_attributes[4] = glGetAttribLocation(m_shaderProgram, "g_atlasInfo");
    m_transform = glGetUniformLocation(m_shaderProgram, "u_transform");
    m_fogMode = glGetUniformLocation(m_shaderProgram, "u_fogMode");
    m_fogLevel = glGetUniformLocation(m_shaderProgram, "u_fogLevel");
    m_fogColor = glGetUniformLocation(m_shaderProgram, "u_fogColor");
    m_fogTable = glGetUniformLocation(m_shaderProgram, "u_fogTable[0]");
    NFS2_ASSERT(m_fogMode>=0 && m_fogColor>=0 && m_fogTable>=0 && m_fogLevel>=0);
    //glUniform1i(glGetUniformLocation(m_shaderProgram, "u_texture"), 0);
}

void GlideRenderer::clear(x86::reg32 color)
{
    m_renderer->setCurrent();
    ensureTarget();
    glDepthMask(true);
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_renderer->m_texture, 0);
    glClearColor(float(color >> 16 & 0xff)/255.0f, float(color >> 8 & 0xff)/255.0f, float(color >> 0 & 0xff)/255.0f, 0.0f);
#ifdef __EMSCRIPTEN__
    glClearDepthf(1.0f);
#else
    glClearDepth(1.0);
#endif
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    m_renderer->clearCurrent();
}

void GlideRenderer::render(x86::reg32 buffer)
{
    m_renderer->m_currentBuffer = buffer;
}

void GlideRenderer::flush()
{
    DrawCall dcall;
    dcall.zTest = m_zTest;
    dcall.zBuffer = m_zBuffer;
    dcall.alphaBlend = m_alphaBlend;
    dcall.fog = m_fog;
    dcall.lastTriangle = m_vertexCount;
    appendGlideDrawCall(m_drawCalls,dcall);
}

void GlideRenderer::swap()
{
    webperf::frame(true);
    const double began = webperf::now();
    webperf::add(webperf::GlideVertices, m_vertexCount);
    m_renderer->setCurrent();
    ensureTarget();
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_renderer->m_texture, 0);
#ifndef __EMSCRIPTEN__
    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
    SDL_GL_SetSwapInterval(mode ? (int)(mode->refresh_rate / 60) : 1);
#endif
    if (m_vertexCount)
    {
        flush();
        glViewport(0, 0, m_renderer->m_width, m_renderer->m_height);
        if (m_reportDraw) {
            GLint viewport[4]={},framebuffer=0;
            glGetIntegerv(GL_VIEWPORT,viewport); glGetIntegerv(GL_FRAMEBUFFER_BINDING,&framebuffer);
            SDL_Log("[video] Glide draw framebuffer=%d viewport=%d,%d,%d,%d target=%ux%u",
                framebuffer,viewport[0],viewport[1],viewport[2],viewport[3],m_targetWidth,m_targetHeight);
            m_reportDraw=false;
        }
#ifdef __EMSCRIPTEN__
        float matrix[16] = {
            2.0f / m_renderer->m_width, 0, 0, 0,
            0, 2.0f / m_renderer->m_height, 0, 0,
            0, 0, 2.0f / 65536.0f, 0,
            -1, -1, -1, 1
        };
        glBindVertexArray(m_vertexArray);
        glUseProgram(m_shaderProgram);
#else
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, m_renderer->m_width, 0, m_renderer->m_height, 0, -65536.0f);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glUseProgram(m_shaderProgram);
        float matrix[16];
        glGetFloatv(GL_PROJECTION_MATRIX, matrix);
#endif
        glUniformMatrix4fv(m_transform, 1, GL_FALSE, matrix);
        glBindTexture(GL_TEXTURE_2D, m_atlas);
        glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);
        glBufferData(GL_ARRAY_BUFFER, sizeof(GlVertex)*m_vertexCount, m_vertices, GL_STREAM_DRAW);
        glVertexAttribPointer(m_attributes[0], 3, GL_FLOAT, GL_FALSE, sizeof(GlVertex), 0);
        glEnableVertexAttribArray(m_attributes[0]);
        glVertexAttribPointer(m_attributes[1], 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(GlVertex), (const void*)(4*3));
        glEnableVertexAttribArray(m_attributes[1]);
        glVertexAttribPointer(m_attributes[2], 2, GL_FLOAT, GL_FALSE, sizeof(GlVertex), (const void*)(4*4));
        glEnableVertexAttribArray(m_attributes[2]);
        glVertexAttribPointer(m_attributes[3], 4, GL_FLOAT, GL_FALSE, sizeof(GlVertex), (const void*)(4*6));
        glEnableVertexAttribArray(m_attributes[3]);
        glVertexAttribPointer(m_attributes[4], 4, GL_FLOAT, GL_FALSE, sizeof(GlVertex), (const void*)(4*10));
        glEnableVertexAttribArray(m_attributes[4]);
        x86::reg32 first = 0;
        GlideFog uploaded;
        bool haveFogUniforms=false;
        for (std::vector<DrawCall>::const_iterator it = m_drawCalls.begin(); it != m_drawCalls.end(); ++it)
        {
            if (!haveFogUniforms || it->fog!=uploaded) {
                glUniform1i(m_fogMode,it->fog.mode);
                glUniform1i(m_fogLevel,int(it->fog.level));
                if (it->fog.mode==2) {
                    NFS2_ASSERT(it->fog.tableLoaded);
                    const auto color=it->fog.rgb();
                    GLfloat table[64];
                    for (unsigned i=0;i<64;++i) table[i]=it->fog.table[i]/255.f;
                    glUniform3fv(m_fogColor,1,color.data());
                    glUniform1fv(m_fogTable,64,table);
                }
                uploaded=it->fog;haveFogUniforms=true;
            }
            reportFogBatch(*it,first);
            if (it->zTest)
            {
                glEnable(GL_DEPTH_TEST);
            }
            else
            {
                glDisable(GL_DEPTH_TEST);
            }
            glDepthMask(it->zBuffer ? GL_TRUE : GL_FALSE);
            if (it->alphaBlend)
            {
                glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
            }
            else
            {
                glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ONE, GL_ZERO);
            }
            webperf::add(webperf::GlideDraws);
            glDrawArrays(GL_TRIANGLES, first, it->lastTriangle-first);
            first = it->lastTriangle;
        }
        m_drawCalls.clear();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glUseProgram(0);
    glFlush();
    glBindTexture(GL_TEXTURE_2D, m_renderer->m_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    webperf::sample(webperf::GlideSubmit, webperf::now()-began);
    m_renderer->present();
    m_renderer->clearCurrent();
    m_vertexCount = 0;
#ifdef NFS_WEB_TEXTURE_TRACE
    if(m_wallCapture.active()) {
        auto& samples=m_wallCapture.samples;
        std::sort(samples.begin(),samples.end(),[](const auto& a,const auto& b){return a.coverage>b.coverage;});
        SDL_Log("[wall capture] renderer=%u request=%u frame=%u uploadEpoch=%u materials=%u omitted=%u invalid=%u ROI=right60..100,y25..85 (submitted bounds, not pixel visibility)",
            m_renderer->getResourceIndex(),m_wallRequest,++m_wallFrame,m_textureUploads,unsigned(samples.size()),m_wallCapture.omitted,m_wallCapture.invalid);
        for(unsigned i=0;i<std::min(6u,unsigned(samples.size()));++i) {
            const auto& s=samples[i];const auto& k=s.key.values;
            SDL_Log("[wall material] request=%u frame=%u rank=%u address=0x%x tile=%u,%u size=%u requestedClamp=%u,%u effective=per-axis-clamp/wrap requestedMip=%u blend=%u triangles=%u edgeVertices=%u S=%.6g..%.6g T=%.6g..%.6g coverage=%.6g (CPU conservative bounds; not GPU readback)",
                m_wallRequest,m_wallFrame,i,k[0],k[1],k[2],k[3],k[4],k[5],k[6],k[7],s.triangles,s.outside,
                double(s.minS),double(s.maxS),double(s.minT),double(s.maxT),s.coverage);
        }
        m_wallCapture.finishFrame();
    }
    const auto request=wallCaptureRequest();
    if(request!=m_wallRequest) {
        m_wallRequest=request;m_wallFrame=0;m_wallCapture.arm();
        SDL_Log("[wall capture] armed request=%u renderer=%u; next two submitted frames; no render state changed",request,m_renderer->getResourceIndex());
    }
#endif
}

x86::reg32 GlideRenderer::textureMemStart(x86::reg32 tmu)
{
    return m_tmus[tmu]->textureMemStart() + sizeof(GlTextureSlot*);
}

x86::reg32 GlideRenderer::textureMemEnd(x86::reg32 tmu)
{
    return m_tmus[tmu]->textureMemEnd();
}

x86::reg32 GlideRenderer::getTextureMemSize(x86::reg32 /*largeMipmapSize*/, x86::reg32 /*smallMipmapSize*/, TextureFormat /*format*/)
{
    return sizeof(GlTextureSlot*);
}

void GlideRenderer::setZWrite(bool enable)
{
    if (enable != m_zBuffer)
    {
        flush();
        m_zBuffer = enable;
    }
}

void GlideRenderer::setZTest(bool enable)
{
    if (enable != m_zTest)
    {
        flush();
        m_zTest = enable;
    }
}

void GlideRenderer::setAlphaBlendDst(AlphaBlend method)
{
    if (m_alphaBlend != (method == AB_1mSrcAlpha))
    {
        flush();
        m_alphaBlend = method == AB_1mSrcAlpha;
    }
}

void GlideRenderer::setColorFactor(float colorFactor)
{
    m_colorFactor = colorFactor;
}

void GlideRenderer::setAlphaFactor(float alphaFactor)
{
    m_alphaFactor = alphaFactor;
}

void GlideRenderer::setTextureClamp(x86::reg32 s,x86::reg32 t)
{
    if(!m_textureAddress.set(s,t)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[texture address] unsupported S=%u T=%u; supported Wrap=0 Clamp=1",s,t);
        NFS2_ASSERT(false);
    }
    // No flush: all three vertices own the same mask, flat-interpolated by GL.
    // Changing this state must not retroactively alter an earlier triangle.
}

void GlideRenderer::changeFog(const GlideFog& next,const char* event)
{
    if (m_fog==next) return;
    flush(); // Close the OLD state; queued triangles must retain their snapshot.
    m_fog=next;
    if (webFogFullTrace() && m_fogReports++<16)
        SDL_Log("[fog] event=%s mode=%u color=0x%08x tableLoaded=%u endpoints=%u,%u (bounded state reports)",
            event,m_fog.mode,m_fog.color,unsigned(m_fog.tableLoaded),m_fog.table.front(),m_fog.table.back());
}

void GlideRenderer::setFogMode(x86::reg32 mode)
{
    if (!GlideFog::supportedMode(mode)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[fog] unsupported mode=0x%x; supported Off=0 and table=2",mode);
        NFS2_ASSERT(false);
    }
    auto next=m_fog;next.mode=mode;changeFog(next,"mode");
}

void GlideRenderer::setFogColor(x86::reg32 color)
{
    if (m_colorFormat!=0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[fog] unsupported color format=%u; pinned driver requires ARGB=0",m_colorFormat);
        NFS2_ASSERT(false);
    }
    auto next=m_fog;next.color=color;changeFog(next,"color");
}

void GlideRenderer::setFogTable(const uint8_t* table,x86::reg32 guestSource)
{
    auto next=m_fog;next.upload(table);
    if (webFogFullTrace() && m_reportedFogTables.size()<4 && std::find(m_reportedFogTables.begin(),m_reportedFogTables.end(),next.table)==m_reportedFogTables.end()) {
        m_reportedFogTables.push_back(next.table);
        char hex[129];
        for (unsigned i=0;i<64;++i) std::snprintf(hex+2*i,3,"%02x",unsigned(next.table[i]));
        SDL_Log("[fog table] renderer=%u hash=%08x source=0x%x count=64 hex=%s (FNV-1a-32; first four distinct tables per renderer)",
            m_renderer->getResourceIndex(),next.tableHash(),guestSource,hex);
    }
    changeFog(next,"table-copy");
}

void GlideRenderer::reportFogBatch(const DrawCall& call,x86::reg32 first)
{
    if (std::find(m_reportedFogBatches.begin(),m_reportedFogBatches.end(),call.fog)!=m_reportedFogBatches.end()) return;
    unsigned captured=0;
    for (const auto& old:m_reportedFogBatches) if (old.level==call.fog.level && old.mode==call.fog.mode) ++captured;
    if (captured>=(call.fog.mode==2 ? 2u : 1u)) return;
    NFS2_ASSERT(first+3<=call.lastTriangle);
    m_reportedFogBatches.push_back(call.fog);
    const auto rgb=call.fog.rgb();
    const float q=m_vertices[first].u2;
    SDL_Log("[fog level] formulaVersion=3 renderer=%u level=%s nativeMode=%u loaded=%u hash=%08x q=%.9g original=%.9g applied=%.9g (CPU prediction; game Off and pass states retained)",
        m_renderer->getResourceIndex(),fogLevelName(call.fog.level),call.fog.mode,unsigned(call.fog.tableLoaded),call.fog.tableHash(),
        double(q),double(call.fog.originalFactor(q)),double(call.fog.factor(q)));
    if (!webFogFullTrace()) return;
    SDL_Log("[fog batch] renderer=%u first=%u end=%u mode=%u loaded=%u hash=%08x color=0x%08x rgb=%.9g,%.9g,%.9g clipW=1 interpolation=screen-linear-q alpha=unchanged (bounded per-level states)",
        m_renderer->getResourceIndex(),first,call.lastTriangle,call.fog.mode,unsigned(call.fog.tableLoaded),call.fog.tableHash(),call.fog.color,
        double(rgb[0]),double(rgb[1]),double(rgb[2]));
    for (unsigned i=0;i<3;++i) {
        const float q=m_vertices[first+i].u2;
        if (!std::isfinite(q)) continue; // Fog-On submissions already fail explicitly above.
        const float position=glideFogTablePosition(q);
        const unsigned lo=unsigned(position),hi=std::min(lo+1,63u);
        const float weight=position-lo;
        const float rawUniform=(call.fog.table[lo]/255.f)*(1-weight)+(call.fog.table[hi]/255.f)*weight;
        const float uniformFactor=call.fog.mode==2 ? fogLevelOpacity(rawUniform,int(call.fog.level)) : 0;
        SDL_Log("[fog sample] formulaVersion=3 renderer=%u hash=%08x mode=%u level=%u loaded=%u vertex=%u q=%.9g W=%.9g position=%.9g lo=%u hi=%u values=%u,%u weight=%.9g factorCPU=%.9g factorUniformCPU=%.9g (CPU prediction, not GPU readback)",
            m_renderer->getResourceIndex(),call.fog.tableHash(),call.fog.mode,unsigned(call.fog.level),unsigned(call.fog.tableLoaded),first+i,double(q),q>0 ? double(1/q) : 0.,double(position),
            lo,hi,unsigned(call.fog.table[lo]),unsigned(call.fog.table[hi]),double(weight),double(call.fog.factor(q)),double(uniformFactor));
    }
}

void GlideRenderer::setTexture(x86::reg32 tmu, x86::reg32 address)
{
    NFS2_ASSERT(tmu == 0);
    GlTextureSlot** info = m_tmus[tmu]->getTextureInfo(address);
    NFS2_ASSERT(*info);
    m_traceTextureAddress=address;
    m_textureOffsetW = 256 >> (*info)->lod;
    m_textureOffsetX = (*info)->x;
    m_textureOffsetY = (*info)->y;
    if (m_textureBindings<8) {
        ++m_textureBindings;
        SDL_Log("[texture bind] renderer=%u address=0x%x tile=%u,%u size=%u uploadEpoch=%u (first eight binds; address is a virtual TMU token, not a file ID)",
            m_renderer->getResourceIndex(),address,m_textureOffsetX,m_textureOffsetY,m_textureOffsetW,m_textureUploads);
    }
}

void GlideRenderer::observeTextureState(GlideObservedState state,x86::reg32 a,x86::reg32 b,x86::reg32 caller)
{
    // Retain the current request even when the distinct-state log is capped or
    // a previously seen value recurs. Do not apply unsupported state here.
    if(state==GlideObservedState::Clamp) {m_requestedClampS=a;m_requestedClampT=b;}
    if(state==GlideObservedState::Mipmap) {m_requestedMip=a;m_requestedLodBlend=b;}
    if (m_observedTextureStates.size()>=24) return;
    const std::array<x86::reg32,3> key{unsigned(state),a,b};
    if (std::find(m_observedTextureStates.begin(),m_observedTextureStates.end(),key)!=m_observedTextureStates.end()) return;
    m_observedTextureStates.push_back(key);
    static const char* names[]={"filter","clamp","mipmap","lodBiasFloatBits","clipMin","clipMax","cull",
        "alphaReference","alphaFunction","chromaMode","uploadEvenOdd","sourceEvenOdd"};
    static const char* effects[]={"weighted bilinear; level zero only","applied per-axis wrap=0/clamp=1; triangle snapshot","ignored; level zero only","ignored",
        "ignored","ignored","ignored","fixed discard alpha<1/16","fixed discard alpha<1/16","ignored","ignored","ignored"};
    SDL_Log("[glide requested] renderer=%u state=%s a=0x%x b=0x%x stackWord=0x%x effective=%s (first 24 distinct states; stack word is not a proven return PC)",
        m_renderer->getResourceIndex(),names[unsigned(state)],a,b,caller,effects[unsigned(state)]);
}

void GlideRenderer::setTextureData(x86::reg32 tmu, x86::reg32 address, const void* data,
                                   x86::reg32 largeMipmap, x86::reg32 smallMipmap, TextureFormat format,
                                   x86::reg32 guestSource,x86::reg32 caller)
{
    webperf::Scope measured(webperf::TextureUpload);
    NFS2_ASSERT(tmu == 0);
    x86::reg32 largeMipmapSize = 256 >> largeMipmap;
    x86::reg32 smallMipmapSize = 256 >> smallMipmap;

    m_renderer->setCurrent();
    glBindTexture(GL_TEXTURE_2D, m_atlas);
    GlTextureSlot** info = m_tmus[tmu]->getTextureInfo(address);
    const bool replaced=*info;
    GlTextureSlot old{};
    if (*info)
    {
        old=**info;
        m_tmus[tmu]->returnTextureSlot(*info);
    }
    *info = m_tmus[tmu]->reserveTextureSlot(largeMipmap);

    x86::reg32 x = (*info)->x;
    x86::reg32 y = (*info)->y;
    ++m_textureUploads;
    if (m_textureUploads<=8 || (replaced && m_textureReplacementReports++<8))
        SDL_Log("[texture upload] renderer=%u epoch=%u address=0x%x source=0x%x stackWord=0x%x tile=%u,%u size=%u format=%u lod=%u..%u replaced=%u queuedVertices=%u (only largest level uploaded; bounded)",
            m_renderer->getResourceIndex(),m_textureUploads,address,guestSource,caller,x,y,largeMipmapSize,unsigned(format),largeMipmap,smallMipmap,unsigned(replaced),m_vertexCount);
    // Diagnose the deferred-atlas lifetime separately; do not flush/reorder draws
    // or alter allocation policy without identifying an actual game occurrence.
#ifdef NFS_WEB_TEXTURE_TRACE
    if (replaced && m_vertexCount && m_textureInspections++<16) {
        unsigned queuedUses=0;
        const unsigned oldWidth=256>>old.lod;
        for (unsigned i=0;i<m_vertexCount;++i)
            if ((m_vertices[i].colorCombine!=0 || m_vertices[i].alphaCombine!=0) &&
                m_vertices[i].offX==old.x && m_vertices[i].offY==old.y && m_vertices[i].width==oldWidth) ++queuedUses;
        const bool overlap=x<old.x+oldWidth && old.x<x+largeMipmapSize && y<old.y+oldWidth && old.y<y+largeMipmapSize;
        SDL_Log("[texture lifetime] renderer=%u epoch=%u address=0x%x oldTile=%u,%u,%u newTile=%u,%u,%u queuedOldVertices=%u overlap=%u (CPU queue evidence; first 16 pending replacements)",
            m_renderer->getResourceIndex(),m_textureUploads,address,old.x,old.y,oldWidth,x,y,largeMipmapSize,queuedUses,unsigned(overlap));
    }
#else
    NFS2_USE(old);
#endif
    x86::reg32* textureData = reinterpret_cast<x86::reg32*>(malloc(largeMipmapSize*largeMipmapSize*4));
    x86::reg32 lod = 0;
    for (; largeMipmapSize >= smallMipmapSize; ++lod, largeMipmapSize >>= 1)
    {
        const x86::reg16* pixelData = reinterpret_cast<const x86::reg16*>(data);
        for (x86::reg32 i = 0; i < largeMipmapSize*largeMipmapSize; ++i)
        {
            textureData[i] = 0;
            switch(format)
            {
            case TF_RGB_565:
                textureData[i] = ((pixelData[i] & 0xf800) << 16)
                               | ((pixelData[i] & 0x07e0) << 13)
                               | ((pixelData[i] & 0x001f) << 11)
                               | 0xff;
                break;
            case TF_ARGB_1555:
                textureData[i] = (((pixelData[i] & 0x7c00) >> 10) * 0xff / 0x1f) << 24
                               | (((pixelData[i] & 0x03e0) >> 5) * 0xff / 0x1f)  << 16
                               | (((pixelData[i] & 0x001f) >> 0) * 0xff / 0x1f)  << 8
                               | ((pixelData[i] & 0x8000) ? 0xff : 0x00);
                break;
            case TF_ARGB_4444:
                {
                    x86::reg8 r = pixelData[i] >> 8  & 0xf;
                    x86::reg8 g = pixelData[i] >> 4  & 0xf;
                    x86::reg8 b = pixelData[i]       & 0xf;
                    x86::reg8 a = pixelData[i] >> 12 & 0xf;
                    textureData[i] = r << 28
                                   | r << 24
                                   | g << 20
                                   | g << 16
                                   | b << 12
                                   | b << 8
                                   | a << 4
                                   | a;
                    break;
                    }
            default:
                NFS2_ASSERT(false);
            }
        }
#ifdef __EMSCRIPTEN__
        for (x86::reg32 i = 0; i < largeMipmapSize*largeMipmapSize; ++i)
            textureData[i] = __builtin_bswap32(textureData[i]);
        glTexSubImage2D(GL_TEXTURE_2D, lod, x, y, largeMipmapSize, largeMipmapSize, GL_RGBA, GL_UNSIGNED_BYTE, textureData);
#else
        glTexSubImage2D(GL_TEXTURE_2D, lod, x, y, largeMipmapSize, largeMipmapSize, GL_RGBA, GL_UNSIGNED_INT_8_8_8_8, textureData);
#endif
        data = pixelData + largeMipmapSize * largeMipmapSize;
        break;
    }
    for (x86::reg32 mmSize = largeMipmapSize; mmSize >= 1; ++lod, mmSize >>= 1)
    {
        /* TODO */
        //glTexSubImage2D(GL_TEXTURE_2D, lod, 0, 0, mmSize, mmSize, GL_RGBA, GL_UNSIGNED_INT_8_8_8_8, textureData);
    }
    free(textureData);
    m_renderer->clearCurrent();
}

void GlideRenderer::drawTriangle(const GrVertex* a, const GrVertex* b, const GrVertex* c)
{
#ifdef NFS_WEB_TEXTURE_TRACE
    if(m_wallCapture.active()) {
        const WallMaterialKey key{{m_traceTextureAddress,m_textureOffsetX,m_textureOffsetY,m_textureOffsetW,
            m_requestedClampS,m_requestedClampT,m_requestedMip,m_requestedLodBlend}};
        m_wallCapture.triangle(key,{{{a->x,a->y,a->oow,a->tmuvtx[0].sow,a->tmuvtx[0].tow},
            {b->x,b->y,b->oow,b->tmuvtx[0].sow,b->tmuvtx[0].tow},
            {c->x,c->y,c->oow,c->tmuvtx[0].sow,c->tmuvtx[0].tow}}},
            m_renderer->getWidth(),m_renderer->getHeight(),m_colorFactor!=0 || m_alphaFactor!=0,m_zTest);
    }
#endif
    const auto level=webFogLevel();
    if (level!=m_fog.level) {auto next=m_fog;next.level=level;changeFog(next,"web-level");}
    if (m_fog.mode==2) {
        NFS2_ASSERT(m_fog.tableLoaded && std::isfinite(a->oow) && std::isfinite(b->oow) && std::isfinite(c->oow));
        if (webFogFullTrace() && m_reportFogDraw) {
            SDL_Log("[fog] first table-fog triangle reciprocalW=%g,%g,%g color=0x%08x source=%ux%u; RGB after texture, alpha unchanged",
                double(a->oow),double(b->oow),double(c->oow),m_fog.color,m_renderer->getWidth(),m_renderer->getHeight());
            m_reportFogDraw=false;
        }
    }
    NFS2_ASSERT(65535.f - a->ooz >= 0.f);
    NFS2_ASSERT(65535.f - b->ooz >= 0.f);
    NFS2_ASSERT(65535.f - c->ooz >= 0.f);
    NFS2_ASSERT(65535.f - a->ooz <= 65535.f);
    NFS2_ASSERT(65535.f - b->ooz <= 65535.f);
    NFS2_ASSERT(65535.f - c->ooz <= 65535.f);
    m_vertices[m_vertexCount].x = a->x;
    m_vertices[m_vertexCount].y = a->y;
    m_vertices[m_vertexCount].z = a->ooz;
    m_vertices[m_vertexCount].color = (x86::reg8)(a->r)
                                    | (x86::reg8)(a->g) << 8
                                    | (x86::reg8)(a->b) << 16
                                    | (x86::reg8)(a->a) << 24;
    m_vertices[m_vertexCount].u = a->tmuvtx[0].sow;
    m_vertices[m_vertexCount].v = a->tmuvtx[0].tow;
    m_vertices[m_vertexCount].colorCombine = m_colorFactor;
    m_vertices[m_vertexCount].alphaCombine = m_alphaFactor;
    m_vertices[m_vertexCount].atlasSize = s_atlasSize;
    m_vertices[m_vertexCount].texWrap = float(m_textureAddress.wrapMask());
    m_vertices[m_vertexCount].u2 = a->oow;
    m_vertices[m_vertexCount].width = float(m_textureOffsetW);
    m_vertices[m_vertexCount].offX = float(m_textureOffsetX);
    m_vertices[m_vertexCount].offY = float(m_textureOffsetY);
    m_vertexCount++;
    
    m_vertices[m_vertexCount].x = b->x;
    m_vertices[m_vertexCount].y = b->y;
    m_vertices[m_vertexCount].z = b->ooz;
    m_vertices[m_vertexCount].color = (x86::reg8)(b->r)
                                              | (x86::reg8)(b->g) << 8
                                              | (x86::reg8)(b->b) << 16
                                              | (x86::reg8)(b->a) << 24;
    m_vertices[m_vertexCount].u = b->tmuvtx[0].sow;
    m_vertices[m_vertexCount].v = b->tmuvtx[0].tow;
    m_vertices[m_vertexCount].colorCombine = m_colorFactor;
    m_vertices[m_vertexCount].alphaCombine = m_alphaFactor;
    m_vertices[m_vertexCount].atlasSize = s_atlasSize;
    m_vertices[m_vertexCount].texWrap = float(m_textureAddress.wrapMask());
    m_vertices[m_vertexCount].u2 = b->oow;
    m_vertices[m_vertexCount].width = float(m_textureOffsetW);
    m_vertices[m_vertexCount].offX = float(m_textureOffsetX);
    m_vertices[m_vertexCount].offY = float(m_textureOffsetY);
    m_vertexCount++;

    m_vertices[m_vertexCount].x = c->x;
    m_vertices[m_vertexCount].y = c->y;
    m_vertices[m_vertexCount].z = c->ooz;
    m_vertices[m_vertexCount].color = (x86::reg8)(c->r)
                                              | (x86::reg8)(c->g) << 8
                                              | (x86::reg8)(c->b) << 16
                                              | (x86::reg8)(c->a) << 24;
    m_vertices[m_vertexCount].u = c->tmuvtx[0].sow;
    m_vertices[m_vertexCount].v = c->tmuvtx[0].tow;
    m_vertices[m_vertexCount].colorCombine = m_colorFactor;
    m_vertices[m_vertexCount].alphaCombine = m_alphaFactor;
    m_vertices[m_vertexCount].texWrap = float(m_textureAddress.wrapMask());
    m_vertices[m_vertexCount].u2 = c->oow;
    m_vertices[m_vertexCount].atlasSize = s_atlasSize;
    m_vertices[m_vertexCount].width = float(m_textureOffsetW);
    m_vertices[m_vertexCount].offX = float(m_textureOffsetX);
    m_vertices[m_vertexCount].offY = float(m_textureOffsetY);
    m_vertexCount++;

    NFS2_ASSERT(m_vertexCount < s_maxVertexCount);
}

}
