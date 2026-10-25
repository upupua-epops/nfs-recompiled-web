// Browser contract probe: real SDL window/context, synthetic app and no game data.
#include <lib/window.h>
#include <winapi/user32.h>
#include <winapi/kernel32.h>
#include <emscripten/threading.h>
#include <emscripten/html5_webgl.h>
#include <GLES3/gl3.h>
#include <cstdio>
#include <cstring>

class GeometryApp : public win32::WinApplication {
public: GeometryApp():WinApplication("geometry-test",0x400000,{}){}
};

static void browserGeometry(const char* stage) {
    MAIN_THREAD_EM_ASM({
        const c=document.getElementById('canvas');const r=c.getBoundingClientRect();
        Module.print('[geometry-browser] '+JSON.stringify({stage:UTF8ToString($0),canvas:[c.width,c.height],css:[r.width,r.height],dpr:devicePixelRatio,aspect:getComputedStyle(c).aspectRatio}));
    },stage);
}

int main(int argc,char** argv) {
    using namespace win32;using namespace win32::user32;
    const bool baseline=argc>1 && !std::strcmp(argv[1],"--baseline-report");
    NFS2_ASSERT(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS));
    {
        GeometryApp app;x86::CPU cpu{};
        auto hwnd=CreateWindowExA(&app,cpu,0,"geometry","Geometry contract",0,0,0,800,600,0,0,0,nullptr);
        NFS2_ASSERT(hwnd);
        int count=0;auto** windows=SDL_GetWindows(&count);NFS2_ASSERT(count==1);
        auto* native=windows[0];SDL_free(windows);
        auto context=SDL_GL_CreateContext(native);NFS2_ASSERT(context);
        RECT rect{};int w=0,h=0;
        NFS2_ASSERT(SDL_GetWindowSize(native,&w,&h));
        NFS2_ASSERT(GetClientRect(&app,cpu,hwnd,&rect));
        std::printf("GEOMETRY-CREATE requested=800x600 SDL=%dx%d client=%dx%d\n",w,h,int(rect.right),int(rect.bottom));
        browserGeometry("create");
        const bool mismatch=(w!=800 || h!=600 || rect.right!=w || rect.bottom!=h);
        bool moved=SetWindowPos(&app,cpu,hwnd,0,80,60,640,480,0x14);
        NFS2_ASSERT(SDL_GetWindowSize(native,&w,&h));GetClientRect(&app,cpu,hwnd,&rect);
        POINT point{0,0};bool converted=ClientToScreen(&app,cpu,hwnd,&point);
        std::printf("GEOMETRY-POS result=%d SDL=%dx%d client=%dx%d origin=%d,%d converted=%d error=%u\n",moved,w,h,int(rect.right),int(rect.bottom),int(point.x),int(point.y),converted,unsigned(kernel32::GetLastError(&app,cpu)));
        browserGeometry("set-position");
        if (baseline) {
            NFS2_ASSERT(mismatch && !moved);
            std::puts("GEOMETRY-BASELINE-BROKEN-CONTRACT-CONFIRMED (not a validation pass)");
        } else {
            NFS2_ASSERT(!mismatch && moved && converted);
            NFS2_ASSERT(w==640 && h==480 && rect.left==0 && rect.top==0 && rect.right==640 && rect.bottom==480);
            NFS2_ASSERT(point.x==80 && point.y==60);
            int resizedW=0,resizedH=0;
            NFS2_ASSERT(emscripten_webgl_get_drawing_buffer_size(emscripten_webgl_get_current_context(),&resizedW,&resizedH)==EMSCRIPTEN_RESULT_SUCCESS);
            NFS2_ASSERT(resizedW==640 && resizedH==480);
            // Draw in the actual resized worker/default framebuffer and inspect
            // committed canvas pixels. This catches a stale offscreen FBO even
            // if canvas attributes / SDL getters report the requested size.
            glViewport(0,0,640,480);glDisable(GL_DEPTH_TEST);glEnable(GL_SCISSOR_TEST);
            glScissor(0,240,320,240);glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
            glScissor(320,240,320,240);glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);
            glScissor(0,0,320,240);glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT);
            glScissor(320,0,320,240);glClearColor(1,1,0,1);glClear(GL_COLOR_BUFFER_BIT);
            glDisable(GL_SCISSOR_TEST);glFlush();
            NFS2_ASSERT(emscripten_webgl_commit_frame()==EMSCRIPTEN_RESULT_SUCCESS);
            bool corners=MAIN_THREAD_EM_ASM_INT({
                const c=document.getElementById('canvas');const copy=document.createElement('canvas');
                copy.width=c.width;copy.height=c.height;const ctx=copy.getContext('2d');ctx.drawImage(c,0,0);
                function pixel(x,y,r,g,b){const p=ctx.getImageData(x,y,1,1).data;return p[0]===r&&p[1]===g&&p[2]===b;}
                return pixel(4,4,255,0,0)&&pixel(c.width-5,4,0,255,0)&&pixel(4,c.height-5,0,0,255)&&pixel(c.width-5,c.height-5,255,255,0);
            });
            NFS2_ASSERT(corners);
            std::puts("GEOMETRY-RESIZED-FRAMEBUFFER-CORNERS-PASS");
            kernel32::SetLastError(&app,cpu,1234);
            NFS2_ASSERT(GetClientRect(&app,cpu,hwnd,&rect) && kernel32::GetLastError(&app,cpu)==1234);
            RECT unchanged{1,2,3,4};
            NFS2_ASSERT(!GetClientRect(&app,cpu,0xdead,&unchanged) && kernel32::GetLastError(&app,cpu)==1400);
            NFS2_ASSERT(unchanged.left==1 && unchanged.bottom==4);
            NFS2_ASSERT(!GetClientRect(&app,cpu,hwnd,nullptr) && kernel32::GetLastError(&app,cpu)==87);
            NFS2_ASSERT(!SetWindowPos(&app,cpu,hwnd,0,0,0,320,240,0) && kernel32::GetLastError(&app,cpu)==50);
            NFS2_ASSERT(!SetWindowPos(&app,cpu,hwnd,0,0,0,-1,480,0x14) && kernel32::GetLastError(&app,cpu)==87);
            NFS2_ASSERT(!SetWindowPos(&app,cpu,0xdead,0,0,0,800,600,0x14) && kernel32::GetLastError(&app,cpu)==1400);
            NFS2_ASSERT(GetClientRect(&app,cpu,hwnd,&rect) && rect.right==640 && rect.bottom==480);
            NFS2_ASSERT(SetWindowPos(&app,cpu,hwnd,0,-20,30,-1,-1,0x15)); // NOSIZE ignores cx/cy.
            point={640,480};NFS2_ASSERT(ClientToScreen(&app,cpu,hwnd,&point) && point.x==620 && point.y==510);
            NFS2_ASSERT(SetWindowPos(&app,cpu,hwnd,0,999,999,800,600,0x16)); // NOMOVE ignores X/Y.
            point={0,0};NFS2_ASSERT(ClientToScreen(&app,cpu,hwnd,&point) && point.x==-20 && point.y==30);
            NFS2_ASSERT(GetClientRect(&app,cpu,hwnd,&rect) && rect.right==800 && rect.bottom==600);
            int pixelsW=0,pixelsH=0;NFS2_ASSERT(SDL_GetWindowSizeInPixels(native,&pixelsW,&pixelsH));
            int drawingW=0,drawingH=0;
            NFS2_ASSERT(emscripten_webgl_get_drawing_buffer_size(emscripten_webgl_get_current_context(),&drawingW,&drawingH)==EMSCRIPTEN_RESULT_SUCCESS);
            NFS2_ASSERT(drawingW==pixelsW && drawingH==pixelsH);
            // Emulate a responsive CSS viewport resize only in this probe.
            // Window resolution must remain the last requested game size.
            MAIN_THREAD_EM_ASM({document.getElementById('canvas').style.width='400px';window.dispatchEvent(new Event('resize'));});
            NFS2_ASSERT(SDL_GetWindowSize(native,&w,&h) && w==800 && h==600);
            NFS2_ASSERT(SDL_GetWindowSizeInPixels(native,&pixelsW,&pixelsH) && pixelsW==drawingW && pixelsH==drawingH);
            browserGeometry("css-only-resize");
            MAIN_THREAD_EM_ASM({const r=document.getElementById('canvas').getBoundingClientRect();if(Math.abs(r.width/r.height-4/3)>.001)throw Error('CSS aspect mismatch');});
            MAIN_THREAD_EM_ASM({
                const c=document.getElementById('canvas');const r=c.getBoundingClientRect();
                c.dispatchEvent(new PointerEvent('pointermove',{pointerId:1,pointerType:'mouse',isPrimary:true,clientX:r.left+r.width*.25,clientY:r.top+r.height*.75,bubbles:true}));
            });
            SDL_Event input{};bool pointerSeen=false;float mouseX=0,mouseY=0;
            while (SDL_PollEvent(&input)) if (input.type==SDL_EVENT_MOUSE_MOTION) {
                pointerSeen=true;mouseX=input.motion.x;mouseY=input.motion.y;
            }
            NFS2_ASSERT(pointerSeen && mouseX==200 && mouseY==450);
            std::printf("GEOMETRY-SYNTHETIC-SDL-POINTER-PASS logical=%g,%g (not native input validation)\n",double(mouseX),double(mouseY));
            NFS2_ASSERT(!ClientToScreen(&app,cpu,0xdead,&point) && kernel32::GetLastError(&app,cpu)==1400);
            NFS2_ASSERT(!ClientToScreen(&app,cpu,hwnd,nullptr) && kernel32::GetLastError(&app,cpu)==87);
            RECT borderless{0,0,640,480};NFS2_ASSERT(AdjustWindowRect(&app,cpu,&borderless,0,0));
            NFS2_ASSERT(borderless.right==640 && borderless.bottom==480);
            NFS2_ASSERT(AdjustWindowRect(&app,cpu,&borderless,0x80000000,0));
            NFS2_ASSERT(!AdjustWindowRect(&app,cpu,nullptr,0,0) && kernel32::GetLastError(&app,cpu)==87);
            NFS2_ASSERT(!AdjustWindowRect(&app,cpu,&borderless,0,1) && kernel32::GetLastError(&app,cpu)==50);
            std::puts("GEOMETRY-CONTRACT-TEST-PASS (not native input/gameplay validation)");
        }
        SDL_GL_DestroyContext(context);app.freeResource(hwnd);
    }
    SDL_Quit();return 0;
}
