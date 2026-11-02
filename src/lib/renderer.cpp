#include <lib/webperformance.h>
#include <lib/webstacktrace.h>
#include <lib/renderer.h>
#include <lib/videomemory.h>
#include <lib/window.h>
#include <lib/gamepad.h>
#include <SDL3/SDL.h>
#ifdef __EMSCRIPTEN__
#include <GLES3/gl3.h>
#include <lib/webglperformance.h>
#include <emscripten/html5_webgl.h>
#include <lib/webdiagnostics.h>
#else
#include <SDL3/SDL_opengl.h>
#include <GL/gl.h>
#endif

namespace win32
{

#ifndef __EMSCRIPTEN__
void GLAPIENTRY errorCallback(GLenum /*source*/, GLenum type, GLuint /*id*/, GLenum severity, GLsizei /*length*/, const GLchar* message, const void* /*userParam*/)
{
    if (severity != GL_DEBUG_SEVERITY_NOTIFICATION)
    SDL_LogError(SDL_LOG_CATEGORY_RENDER, "OpenGL: %s type = 0x%x, severity = 0x%x, \"%s\"\n",
            (type == GL_DEBUG_TYPE_ERROR ? "** GL ERROR **" : ""),
            type, severity, message);
}
PFNGLDEBUGMESSAGECALLBACKPROC glDebugMessageCallback;
#else
static GLuint compilePresentationShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Presentation shader: %s", log);
        NFS2_ASSERT(success);
    }
    return shader;
}
#endif

Renderer::Renderer(WinApplication* application, Window *window)
    :   m_application(application)
    ,   m_window(window)
    ,   m_sdlWindow(window ? window->m_window : nullptr)
    ,   m_renderer(nullptr) // SDL_GLContext, not an SDL_Renderer
    ,   m_videoMemory(nullptr)
    ,   m_currentBuffer(0)
    ,   m_width(0)
    ,   m_height(0)
    ,   m_depth(16)
    ,   m_colorPalette()
{
    NFS2_ASSERT(m_sdlWindow);
#ifdef __EMSCRIPTEN__
    traceWebCanvas("before SDL_GL_CreateContext");
    // DirectDraw and Glide have separate Renderer instances for the same SDL
    // window. SDL's browser backend supports one WebGL context per window.
    m_webContext = m_window->m_webContext.lock();
    if (m_webContext)
    {
        m_renderer = m_webContext.get();
        traceWebGraphics("Reuse SDL_GLContext for window", m_sdlWindow, m_renderer, true);
    }
    else
    {
#endif
    SDL_ClearError();
    m_renderer = SDL_GL_CreateContext(m_sdlWindow);
#ifdef __EMSCRIPTEN__
    // Capture SDL's error immediately, before allocation or other SDL calls.
    traceWebGraphics("SDL_GL_CreateContext", m_sdlWindow, m_renderer,
                     m_renderer != nullptr, m_renderer ? nullptr : SDL_GetError());
    if (m_renderer)
    {
        m_webContext = std::shared_ptr<void>(m_renderer, [](void* context) {
            SDL_GL_DestroyContext(static_cast<SDL_GLContext>(context));
        });
        m_window->m_webContext = m_webContext;
    }
    }
#else
    if (!m_renderer) SDL_LogError(SDL_LOG_CATEGORY_RENDER, "SDL_GL_CreateContext: %s", SDL_GetError());
#endif
    NFS2_ASSERT(m_renderer);
    m_videoMemory = new MemMap(VideoLayout::LegacyCapacity);
    setCurrent();
#ifndef __EMSCRIPTEN__
    SDL_GL_SetSwapInterval(1);
    glDebugMessageCallback = (PFNGLDEBUGMESSAGECALLBACKPROC)SDL_GL_GetProcAddress("glDebugMessageCallback");
    if (glDebugMessageCallback)
    {
        glEnable(GL_DEBUG_OUTPUT);
        glDebugMessageCallback(errorCallback, 0);
    }
#else
    const char* vertexSource =
        "#version 300 es\n"
        "out vec2 uv;\n"
        "void main() {\n"
        "  vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));\n"
        "  uv = vec2(p.x, 1.0 - p.y);\n"
        "  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
        "}\n";
    const char* fragmentSource =
        "#version 300 es\nprecision highp float;\n"
        "in vec2 uv;\nuniform sampler2D image;\nout vec4 color;\n"
        "void main() { color = texture(image, uv); }\n";
    GLuint vertex = compilePresentationShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = compilePresentationShader(GL_FRAGMENT_SHADER, fragmentSource);
    m_presentProgram = glCreateProgram();
    glAttachShader(m_presentProgram, vertex);
    glAttachShader(m_presentProgram, fragment);
    glLinkProgram(m_presentProgram);
    GLint linked = 0;
    glGetProgramiv(m_presentProgram, GL_LINK_STATUS, &linked);
    NFS2_ASSERT(linked);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    glGenVertexArrays(1, &m_presentVertexArray);
#endif

    glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_2D, m_texture);
#ifndef __EMSCRIPTEN__
    glEnable(GL_TEXTURE_2D);
#endif

    clearCurrent();
}

Renderer::~Renderer()
{
#ifdef __EMSCRIPTEN__
    setCurrent();
    glDeleteProgram(m_presentProgram);
    glDeleteVertexArrays(1, &m_presentVertexArray);
    glDeleteTextures(1, &m_texture);
    clearCurrent();
    // The last Renderer owner destroys the context through m_webContext.
#else
    SDL_GL_DestroyContext(static_cast<SDL_GLContext>(m_renderer));
#endif
    delete m_videoMemory;
}

void Renderer::setCurrent()
{
    m_application->hostGraphicsInterop(true);
    webperf::Scope measured(webperf::Context);
    bool success = SDL_GL_MakeCurrent(m_sdlWindow, static_cast<SDL_GLContext>(m_renderer));
#ifdef __EMSCRIPTEN__
    traceWebGraphics("SDL_GL_MakeCurrent", m_sdlWindow, m_renderer, success, success ? nullptr : SDL_GetError());
#endif
    NFS2_ASSERT(success);
}

void Renderer::clearCurrent()
{
    webperf::Scope measured(webperf::Context);
    bool success = SDL_GL_MakeCurrent(m_sdlWindow, nullptr);
#ifdef __EMSCRIPTEN__
    traceWebGraphics("SDL_GL_MakeCurrent release", m_sdlWindow, nullptr, success, success ? nullptr : SDL_GetError());
#endif
    NFS2_ASSERT(success);
    m_application->hostGraphicsInterop(false);
}

bool Renderer::setVideoMode(x86::reg32 w, x86::reg32 h, x86::reg32 bpp)
{
    VideoLayout requested;
    if (!VideoLayout::checked(w,h,bpp,requested)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "[video] rejected mode=%ux%ux%u capacity=%u supported legacy/856x480/1280x720 formats=8/16", w,h,bpp,VideoLayout::Capacity);
        return false;
    }
    VideoReservation reservation;
    if (!reservation.prepare(requested,m_videoMemory->getBlockSize())) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[video] CPU allocation failed requested=%u bytes; previous mode retained",requested.bankBytes*2);
        return false;
    }
    setCurrent();
#ifdef __EMSCRIPTEN__
    GLint maxTexture=0,maxDepth=0,maxViewport[2]={};
    glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxTexture);glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE,&maxDepth);
    glGetIntegerv(GL_MAX_VIEWPORT_DIMS,maxViewport);
    if (maxTexture<=0 || maxDepth<=0 || maxViewport[0]<=0 || maxViewport[1]<=0 ||
        w>unsigned(maxTexture) || h>unsigned(maxTexture) || w>unsigned(maxDepth) || h>unsigned(maxDepth) ||
        w>unsigned(maxViewport[0]) || h>unsigned(maxViewport[1])) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[video] host limits reject %ux%u texture=%d depth=%d viewport=%dx%d",w,h,maxTexture,maxDepth,maxViewport[0],maxViewport[1]);
        clearCurrent();return false;
    }
#endif
    GLuint candidate = 0;
    glGenTextures(1, &candidate);
    glBindTexture(GL_TEXTURE_2D, candidate);
#ifdef __EMSCRIPTEN__
    glTexImage2D(GL_TEXTURE_2D, 0, bpp==16 ? GL_RGB565 : GL_RGBA8, w, h, 0,
                 bpp==16 ? GL_RGB : GL_RGBA, bpp==16 ? GL_UNSIGNED_SHORT_5_6_5 : GL_UNSIGNED_BYTE, nullptr);
#else
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, nullptr);
#endif
    GLenum error = glGetError();
    if (!candidate || error != GL_NO_ERROR) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "[video] color target allocation failed mode=%ux%ux%u GL=0x%x",w,h,bpp,error);
        glDeleteTextures(1,&candidate); clearCurrent(); return false;
    }
    clearCurrent();
#ifdef __EMSCRIPTEN__
    // Follow the requested mode, never CSS/DPR. Menu and race requests remain
    // independent; the wrapper fullscreen handler does not call this function.
    if (!m_window->setClientSize(w,h)) {
        setCurrent(); glDeleteTextures(1,&candidate); clearCurrent(); return false;
    }
#endif
    setCurrent(); glDeleteTextures(1,&m_texture); m_texture=candidate; clearCurrent();
    reservation.commit(m_videoMemory);
    m_width=w; m_height=h; m_depth=bpp; m_currentBuffer=0; m_reportPresentation=true; m_reportProjection=true;
    SDL_Log("[video] applied renderer=%u mode=%ux%ux%u pitch=%u frameBytes=%u bankBytes=%u banks=2 capacity=%u",
            getResourceIndex(),w,h,bpp,requested.pitch,requested.frameBytes,requested.bankBytes,m_videoMemory->getBlockSize());
    return true;
}

void Renderer::updatePalette(x86::reg32 colorCount, const x86::reg32* colors)
{
    NFS2_ASSERT(colorCount <= 256);
    memcpy(m_colorPalette, colors, colorCount*4);
}

x86::reg32 Renderer::getFrontBuffer() const
{
    x86::reg32 offset=0; NFS2_ASSERT(layout().buffer(m_currentBuffer,m_videoMemory->getBlockSize(),offset));
    return m_videoMemory->getBlockStart() + offset;
}

x86::reg32 Renderer::getBackBuffer() const
{
    x86::reg32 offset=0; NFS2_ASSERT(m_currentBuffer<=1 && layout().buffer(1-m_currentBuffer,m_videoMemory->getBlockSize(),offset));
    return m_videoMemory->getBlockStart() + offset;
}

void Renderer::present()
{
    [[maybe_unused]] const double began = webperf::now();
#ifdef NFS_WEB_PERFORMANCE
    static thread_local double last = 0;
    if (last) webperf::sample(webperf::PresentationInterval, began-last);
    last = began;
#endif
    webperf::add(webperf::Presentations);
    Gamepad::updateKeys();
    glBindTexture(GL_TEXTURE_2D, m_texture);
    int w, h;
    SDL_GetWindowSizeInPixels(m_sdlWindow, &w, &h);
#ifdef __EMSCRIPTEN__
    if (w!=int(m_width) || h!=int(m_height)) {
        // The two Renderer instances share a window. Present the active source
        // at its requested size, including return to a 640x480 menu. No CSS/DPR
        // inference and no additional SDL query on steady-state frames.
        NFS2_ASSERT(m_window->setClientSize(m_width,m_height));
        SDL_GetWindowSizeInPixels(m_sdlWindow,&w,&h);
        m_reportPresentation=true;
    }
#endif

    float gameAspect = float(m_width) / float(m_height);
    float windowAspect = float(w) / float(h);
    int vpX, vpY, vpW, vpH;
    if (windowAspect > gameAspect)
    {
        vpH = h;
        vpW = int(h * gameAspect + 0.5f);
        vpX = (w - vpW) / 2;
        vpY = 0;
    }
    else
    {
        vpW = w;
        vpH = int(w / gameAspect + 0.5f);
        vpX = 0;
        vpY = (h - vpH) / 2;
    }

    glViewport(0, 0, w, h);
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Render the game texture into the aspect-ratio-correct viewport
    glViewport(vpX, vpY, vpW, vpH);
    if (m_reportPresentation) {
        GLint viewport[4]={}, framebuffer=0;
        glGetIntegerv(GL_VIEWPORT,viewport); glGetIntegerv(GL_FRAMEBUFFER_BINDING,&framebuffer);
        SDL_Log("[video] present renderer=%u source=%ux%u drawable=%dx%d guestFramebuffer=%d viewport=%d,%d,%d,%d",
            getResourceIndex(),m_width,m_height,w,h,framebuffer,viewport[0],viewport[1],viewport[2],viewport[3]);
#ifdef __EMSCRIPTEN__
        int drawingWidth=0,drawingHeight=0;
        const auto result=emscripten_webgl_get_drawing_buffer_size(emscripten_webgl_get_current_context(),&drawingWidth,&drawingHeight);
        SDL_Log("[video] drawingBuffer=%dx%d queryResult=%d",drawingWidth,drawingHeight,result);
        MAIN_THREAD_EM_ASM({
            const c=Module['canvas'];
            const r=c.getBoundingClientRect();
            err('[video canvas] backing='+c.width+'x'+c.height+' CSS='+r.width+'x'+r.height+' DPR='+devicePixelRatio);
        });
#endif
        m_reportPresentation=false;
    }
#ifdef __EMSCRIPTEN__
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glUseProgram(m_presentProgram);
    glBindVertexArray(m_presentVertexArray);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
#else
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, m_width, m_height, 0, -1.0f, 1.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glBegin(GL_TRIANGLES);
        glTexCoord2f(0.f, 0.f);
        glVertex3f(0.f, 0.f, 1.f);
        glTexCoord2f(1.f, 0.f);
        glVertex3f(GLfloat(m_width), 0.f, 1.f);
        glTexCoord2f(0.f, 1.f);
        glVertex3f(0.f, GLfloat(m_height), 1.f);

        glTexCoord2f(1.f, 0.f);
        glVertex3f(GLfloat(m_width), 0.f, 1.f);
        glTexCoord2f(1.f, 1.f);
        glVertex3f(GLfloat(m_width), GLfloat(m_height), 1.f);
        glTexCoord2f(0.f, 1.f);
        glVertex3f(0.f, GLfloat(m_height), 1.f);
    glEnd();
#endif
    glFlush();
    SDL_GL_SwapWindow(m_sdlWindow);
#ifdef __EMSCRIPTEN__
    // The worker renders through a main-thread offscreen framebuffer. SDL's
    // browser SwapWindow does not commit that framebuffer without Asyncify.
    const EMSCRIPTEN_RESULT committed = emscripten_webgl_commit_frame();
    traceWebGraphics("emscripten_webgl_commit_frame", m_sdlWindow, m_renderer,
                     committed == EMSCRIPTEN_RESULT_SUCCESS);
    NFS2_ASSERT(committed == EMSCRIPTEN_RESULT_SUCCESS);
    // SDL's browser swap interval does not block a pthread as desktop vsync does.
    webperf::sample(webperf::Present, webperf::now()-began);
    { webperf::Scope pacing(webperf::Pacing);
#ifdef NFS_WEB_STACK_TRACE
      SDL_Delay(stackTracePresentationDelay(16));
#else
      SDL_Delay(16);
#endif
    }
#endif
}

void Renderer::update()
{
    const double uploadStart = webperf::now();
    webperf::add(webperf::SoftwareUploads);
    webperf::add(webperf::UploadBytes, m_width*m_height*(m_depth==16 ? 2 : 4));
    if (m_depth != 16) webperf::add(webperf::PalettePixels, m_width*m_height);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    if (m_depth == 16)
    {
        //MemMap::fillDebugGraph(&m_application->getMemory<x86::reg16>(getFrontBuffer()) + m_width*2);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, m_width, m_height, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, &m_application->getMemory<x86::reg16>(getFrontBuffer()));
    }
    else
    {
        x86::reg8* srcData = &m_application->getMemory<x86::reg8>(getFrontBuffer());
        x86::reg32* screenData = reinterpret_cast<x86::reg32*>(malloc(m_width * m_height * 4));
        NFS2_ASSERT(screenData);
        for (x86::reg32 i = 0; i < m_width*m_height; ++i)
        {
            screenData[i] = m_colorPalette[srcData[i]];
#ifdef __EMSCRIPTEN__
            screenData[i] = __builtin_bswap32(screenData[i]);
#endif
        }
        //MemMap::fillDebugGraph(screenData + m_width*2);
#ifdef __EMSCRIPTEN__
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_width, m_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, screenData);
#else
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_width, m_height, 0, GL_RGBA, GL_UNSIGNED_INT_8_8_8_8, screenData);
#endif
        free(screenData);
    }
    webperf::sample(webperf::SoftwareUpload, webperf::now()-uploadStart);
    present();
}

x86::reg32 Renderer::lock(x86::reg32 index)
{
    if (index > 1) { SDL_LogError(SDL_LOG_CATEGORY_RENDER,"[video] invalid buffer index=%u",index); return 0; }
    return index == 0 ? getFrontBuffer() : getBackBuffer();
}

void Renderer::unlock(x86::reg32 index)
{
    if (index == 0)
    {
        webperf::frame(false);
        setCurrent();
#ifndef __EMSCRIPTEN__
        SDL_GL_SetSwapInterval(0);
#endif
        update();
        clearCurrent();
    }
}

void Renderer::swap()
{
    webperf::frame(false);
    setCurrent();
#ifdef __EMSCRIPTEN__
    // SDL's browser display has refresh_rate=0. Present twice at the 16 ms
    // worker pacing interval rather than skipping all software frames.
    const int presentations = 2;
#else
    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
    SDL_GL_SetSwapInterval(1);
    const int presentations = mode ? (int)(mode->refresh_rate / 30) : 2;
#endif
    m_currentBuffer = 1 - m_currentBuffer;
    for (int i = 0; i < presentations; ++i)
    {
        // We enabled vsync and now render until we have a refresh rate of 30
        update();
    }
    clearCurrent();
}

}
