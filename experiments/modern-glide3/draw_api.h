#pragma once
// Typed Glide3 exports, never generic varargs or native guest pointers.
namespace driver_probe {
void checkPendingDraw(win32::WinApplication*,x86::CPU&,const char*);
void draw_grFogTable(win32::WinApplication*,x86::CPU&,win32::Packed<const void>);
void draw_grFogColorValue(win32::WinApplication*,x86::CPU&,x86::reg32);
void draw_guGammaCorrectionRGB(win32::WinApplication*,x86::CPU&,float,float,float);
void draw_grBufferSwap(win32::WinApplication*,x86::CPU&,x86::reg32);
void draw_grChromakeyValue(win32::WinApplication*,x86::CPU&,x86::reg32);
void draw_grAlphaTestReferenceValue(win32::WinApplication* base,x86::CPU& cpu,x86::reg8 p0);
void draw_grRenderBuffer(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0);
void draw_grBufferClear(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0,x86::reg8 p1,x86::reg32 p2);
void draw_grClipWindow(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0,x86::reg32 p1,x86::reg32 p2,x86::reg32 p3);
void draw_grColorCombine(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2,x86::sreg32 p3,x86::reg32 p4);
void draw_grAlphaCombine(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2,x86::sreg32 p3,x86::reg32 p4);
void draw_grAlphaBlendFunction(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2,x86::sreg32 p3);
void draw_grCullMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0);
void draw_grTexFilterMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2);
void draw_grDitherMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0);
void draw_grChromakeyMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0);
void draw_grAlphaTestFunction(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0);
void draw_grDepthBufferMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0);
void draw_grDepthBufferFunction(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0);
void draw_grDepthMask(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0);
void draw_grFogMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0);
void draw_grDrawTriangle(win32::WinApplication* base,x86::CPU& cpu,win32::Packed<const void> p0,win32::Packed<const void> p1,win32::Packed<const void> p2);
void draw_grDepthBiasLevel(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0);
void draw_grTexMipMapMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::reg32 p2);
void draw_grTexCombine(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2,x86::sreg32 p3,x86::sreg32 p4,x86::reg32 p5,x86::reg32 p6);
void draw_grTexSource(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::reg32 p1,x86::reg32 p2,win32::Packed<const void> p3);
void draw_grTexClampMode(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::sreg32 p1,x86::sreg32 p2);
void draw_grTexLodBiasValue(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,float p1);
void draw_grEnable(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0);
void draw_grDisable(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0);
x86::reg32 draw_grTexDownloadMipMapLevelPartial(win32::WinApplication* base,x86::CPU& cpu,x86::sreg32 p0,x86::reg32 p1,x86::sreg32 p2,x86::sreg32 p3,x86::sreg32 p4,x86::sreg32 p5,x86::reg32 p6,win32::Packed<const void> p7,x86::sreg32 p8,x86::sreg32 p9);
void draw_grVertexLayout(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0,x86::sreg32 p1,x86::reg32 p2);
void draw_grCoordinateSpace(win32::WinApplication* base,x86::CPU& cpu,x86::reg32 p0);
x86::reg32 draw_grLfbLock(win32::WinApplication*,x86::CPU&,x86::reg32,x86::sreg32,x86::sreg32,x86::sreg32,x86::reg32,win32::Packed<void>);
x86::reg32 draw_grLfbUnlock(win32::WinApplication*,x86::CPU&,x86::reg32,x86::sreg32);
void draw_grFinish(win32::WinApplication*,x86::CPU&);
void draw_grDrawLine(win32::WinApplication*,x86::CPU&,win32::Packed<const void>,win32::Packed<const void>);
}
