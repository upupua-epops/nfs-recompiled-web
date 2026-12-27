#pragma once
#ifdef SERVER_2A_AUTHORITY
#include "../server-2a/authority.h"
#endif

#include "frd_probe_mode.h"

#include <nfs3hp.h>
#include "headless_observer.h"
#include "../../modern-glide3/texture_arena.h"
#ifdef SERVER_1B_LIVE_IPX
#include <lib/library.h>
#include "frd_logical_window.h"
#include "room_return_state.h"
#include "world_presentation_observer.h"
#include "../../modern-glide3/draw_contract.h"
#endif

#ifdef SERVER_1B_FRD_SFX
#include "frd_loading_surface.h"
#endif

#include <cstring>
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <set>

namespace frdprobe {
#ifdef SERVER_1B_FRD_SFX
inline thread_local bool loadingSlideTile = false;
#endif
class CpuTextureApp final : public nfs3hp::Application {
    static bool traceViewState()
    {
#if defined(NFS_NETIPX17B) && defined(SERVER_1B_LIVE_IPX)
        // Keep the initial view-state evidence without logging each state change
        // on the guest thread that owns the VM.
        if (observingWorldView) {
            static thread_local unsigned reportedStates = 0;
            if (reportedStates >= 64) return false;
            ++reportedStates;
        }
#endif
#if defined(SERVER_3A_WORLD_PLAYBACK) && defined(SERVER_1B_LIVE_IPX)
        return !server_3a::quietViewDiagnostics || !observingWorldView;
#else
        return true;
#endif
    }
    struct Descriptor {
        uint32_t small, large, aspect, format, data, start, mask, next;
    };
    static_assert(sizeof(Descriptor) == 32 && offsetof(Descriptor, data) == 0x10 &&
                  offsetof(Descriptor, next) == 0x1c);

    struct Texture {
        std::unique_ptr<win32::MemMap> mapping;
        Descriptor descriptor;
        std::vector<uint8_t> pixels;
        bool uploaded = false;
    };

    struct Export { uint32_t slot; const char* name; win32::MethodPtr invoke; };
    static constexpr uint32_t minEdge = 1, maxEdge = driver_glide3::TextureArena::MaxEdge;
#ifdef SERVER_1B_FRD_SFX
    static constexpr bool argb4444 = true;
#else
    static constexpr bool argb4444 = false;
#endif
    static constexpr uint32_t aboutSlot = 0x7a3a5c;
    std::unique_ptr<win32::MemMap> provider = std::unique_ptr<win32::MemMap>(win32::MemMap::tryAllocate(4096));
    std::map<uint32_t, Texture> textures;
    driver_glide3::TextureArena arena;
    uint32_t cursor = 0, head = 0, uploads = 0;
    bool loading = false;
#ifdef SERVER_1B_LIVE_IPX
    std::map<uint32_t, const char*> nativeUnsupportedExports;
    bool nativeModule = false;
    struct StartupState {
        std::optional<uint32_t> displayPolicy;
        uint32_t window = 0;
        std::array<uint32_t, 4> callbacks{};
    } startup;
    static constexpr uint32_t nativeWidth = 640, nativeHeight = 480;
    using ModeTable = std::array<std::array<uint32_t, 10>, 2>;
    // Modern's auxiliary branch writes color+1 at +0x14 and color at +0x18.
    static constexpr ModeTable nativeModes{{{}, {nativeWidth,nativeHeight,16,4,1,3,2,0,0,0}}};
    LoadingSurface preparedMode;
    struct NativeLfb {
        std::unique_ptr<win32::MemMap> descriptorMemory, pixelsMemory;
        // Modern RVA 32c3–32e9. The last DWORD is the buffer to unlock.
        using Descriptor = std::array<uint32_t, 6>;
        Descriptor descriptor{};
        SDL_ThreadID owner = 0;
        uint32_t fs = 0;

        uint32_t address() const { return descriptorMemory ? descriptorMemory->getBlockStart() : 0; }
    } nativeLfb;
    unsigned nativeLfbEvents = 0;
    unsigned nativeTextureReports = 0, nativeTiles = 0, nativeColorReports = 0, nativeGlyphReports = 0;
    unsigned nativePauseGlyphReports = 0;
    unsigned nativeFrontendReports = 0;
    bool nativeDeviceSelected = false;
    void (*nativeBoundary)(win32::WinApplication*, x86::CPU&, const char*) = nullptr;

    bool setNativeStartupState(uint32_t key, uint32_t value)
    {
        if (key == 18) {
            if (value != 0) return false;
            startup.displayPolicy = value;
            return true;
        }
        if (key == 25) {
            if (!value || value != uint32_t(getMemory<uint32_t>(logical::gameWindow)) ||
                !logical::lookup(this, value)) return false;
            startup.window = value;
            return true;
        }
        if (key == 19) {
            constexpr uint32_t eaCallbacks = 0x56afd0;
            if (value != eaCallbacks || !win32::MemMap::containsRange(value, 0x1c)) return false;
            const std::array<uint32_t,4> callbacks{
                getMemory<uint32_t>(value + 4), getMemory<uint32_t>(value + 8),
                getMemory<uint32_t>(value + 0x18), getMemory<uint32_t>(value + 0x14)};
            if (callbacks != std::array<uint32_t,4>{0x4eba70, 0x4cc6d0, 0x5245a0, 0x524550}) return false;
            startup.callbacks = callbacks;
            return true;
        }
        return false;
    }

    bool nativeWindowReady()
    {
        return startup.window && startup.window == uint32_t(getMemory<uint32_t>(logical::gameWindow)) &&
               logical::lookup(this, startup.window);
    }

    bool initializeNativeDisplay()
    {
        if (nativeDeviceSelected || startup.displayPolicy != 0 || !nativeWindowReady() ||
            !startup.callbacks[2] || surface.live() || !textures.empty() || arena.allocations())
            return false;
        if (!preparedMode.open(nativeWidth, nativeHeight)) return false;

        getMemory<ModeTable>(modeTable()) = nativeModes;
        getMemory<uint32_t>(base() + 0x3c) = 1;
        getMemory<uint32_t>(base() + 0x40) = modeTable();
        nativeDeviceSelected = true;
        return true;
    }

    static void nativeInit(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 4), "unmapped native THRASH_init stack");
        const auto expected = self.startup;
        self.expect(cpu, !self.setNativeStartupState(18, 1) && !self.setNativeStartupState(25, 0) &&
                    !self.setNativeStartupState(19, 0) && self.startup.displayPolicy == expected.displayPolicy &&
                    self.startup.window == expected.window && self.startup.callbacks == expected.callbacks,
                    "CPU THRASH startup validation changed state on rejection");
        cpu.eax = self.initializeNativeDisplay();
        std::printf("[cpu-thrash-native-init] result=%u hwnd=0x%x callbacks=%x,%x,%x,%x modes=%u pending=%u surfaceLive=%u\n",
                    uint32_t(cpu.eax), expected.window, expected.callbacks[0], expected.callbacks[1],
                    expected.callbacks[2], expected.callbacks[3], uint32_t(self.getMemory<uint32_t>(self.base() + 0x3c)),
                    unsigned(self.preparedMode.live()), unsigned(self.surface.live()));
        cpu.esp += 4;
    }

    static void nativeSelectDisplay(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 8), "unmapped native THRASH_selectdisplay stack");
        const auto device = self.argument(cpu, 0);
        cpu.eax = device == 0 && self.nativeDeviceSelected && self.nativeWindowReady();
        std::printf("[cpu-thrash-native-display] device=%u result=%u\n", device, uint32_t(cpu.eax));
        cpu.esp += 8;
    }

    static uint16_t packRgb565(const uint8_t* rgba)
    {
        return uint16_t(((rgba[0] >> 3) << 11) | ((rgba[1] >> 2) << 5) | (rgba[2] >> 3));
    }

    uint32_t lockNativeLfb(const x86::CPU& cpu)
    {
        if (nativeLfb.address() || !nativeDeviceSelected || !nativeWindowReady() || !surface.live()) return 0;
        driver_glide3::SurfaceLayout layout{};
        if (!driver_glide3::SurfaceLayout::checked(surface.widthPixels(), surface.heightPixels(), layout)) return 0;

        NativeLfb pending;
        pending.descriptorMemory.reset(win32::MemMap::tryAllocate(sizeof(NativeLfb::Descriptor)));
        pending.pixelsMemory.reset(win32::MemMap::tryAllocate(layout.packedBytes));
        if (!pending.descriptorMemory || !pending.pixelsMemory) return 0;
        const uint32_t pixels = pending.pixelsMemory->getBlockStart();
        auto* destination = reinterpret_cast<uint8_t*>(&getMemory<char>(pixels));
        const unsigned buffer = surface.currentBuffer();
        for (unsigned y = 0; y < layout.height; ++y) {
            const auto* source = surface.rgbaRow(buffer, y);
            for (unsigned x = 0; x < layout.width; ++x) {
                const auto word = packRgb565(source + 4 * x);
                destination[2 * x] = uint8_t(word);
                destination[2 * x + 1] = uint8_t(word >> 8);
            }
            destination += layout.pitch;
        }
        pending.descriptor = {pixels, layout.pitch, 4, layout.width, layout.height, buffer};
        getMemory<NativeLfb::Descriptor>(pending.address()) = pending.descriptor;
        pending.owner = SDL_GetCurrentThreadID();
        pending.fs = cpu.efs;
        nativeLfb = std::move(pending);
        if (nativeLfbEvents++ < 24)
            std::printf("[cpu-thrash-native-lfb-lock] descriptor=0x%x pixels=0x%x pitch=%u format=4 size=%ux%u"
                        " buffer=%u bytes=%u origin=upper-left fs=0x%x\n", nativeLfb.address(), pixels,
                        layout.pitch, layout.width, layout.height, buffer, layout.packedBytes, nativeLfb.fs);
        return nativeLfb.address();
    }

    bool unlockNativeLfb(const x86::CPU& cpu, uint32_t descriptor)
    {
        if (!descriptor || descriptor != nativeLfb.address() || nativeLfb.owner != SDL_GetCurrentThreadID() ||
            nativeLfb.fs != cpu.efs || !surface.live()) return false;
        const NativeLfb::Descriptor published = getMemory<NativeLfb::Descriptor>(descriptor);
        if (published != nativeLfb.descriptor) return false;
        const auto [pixels, pitch, format, w, h, buffer] = published;
        const auto* source = reinterpret_cast<const uint8_t*>(&getMemory<char>(pixels));
        unsigned changed = 0;
        for (unsigned y = 0; y < h; ++y) {
            auto* destination = surface.rgbaRow(buffer, y);
            for (unsigned x = 0; x < w; ++x) {
                const uint16_t word = uint16_t(source[2 * x]) | (uint16_t(source[2 * x + 1]) << 8);
                auto* pixel = destination + 4 * x;
                if (word == packRgb565(pixel)) continue;
                const auto rgba = driver_glide3::decode565(word);
                std::copy(rgba.begin(), rgba.end(), pixel);
                ++changed;
            }
            source += pitch;
        }
        nativeLfb = {};
        if (nativeLfbEvents++ < 24)
            std::printf("[cpu-thrash-native-lfb-unlock] descriptor=0x%x buffer=%u format=%u changed=%u retired=1\n",
                        descriptor, buffer, format, changed);
        return true;
    }

    static void nativeLockWindow(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        if (nativeWorldPixelsOmitted)
            return self.nativeBoundary(app, cpu, "LFB read after omitted world presentation");
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 4), "unmapped native THRASH_lockwindow stack");
        cpu.eax = self.lockNativeLfb(cpu);
        cpu.esp += 4;
    }

    static void nativeUnlockWindow(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 8), "unmapped native THRASH_unlockwindow stack");
        cpu.eax = self.unlockNativeLfb(cpu, self.argument(cpu, 0));
        cpu.esp += 8;
    }

    void closeNativeMode()
    {
        nativeLfb = {};
        selected = 0;
        surface.close();
    }

    static void nativeVideoMode(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 16), "unmapped native THRASH_setvideomode stack");
        const auto mode = self.argument(cpu, 0), colors = self.argument(cpu, 1), aux = self.argument(cpu, 2);
        cpu.eax = 0;
        if (!mode && !colors && !aux && self.textures.empty() && !self.arena.allocations()) {
            self.closeNativeMode();
        } else if (mode == 1 && colors == 2 && aux == 1 && self.nativeDeviceSelected &&
                   self.nativeWindowReady() && !self.nativeLfb.address() && self.textures.empty() &&
                   !self.arena.allocations()) {
            if (self.preparedMode.live()) {
                self.surface = std::move(self.preparedMode);
                self.preparedMode.close();
                cpu.eax = 1;
            } else {
                cpu.eax = self.surface.open(nativeWidth, nativeHeight);
            }
            if (cpu.eax) {
                // Modern's mode initializer at RVA 2110 selects these
                // states before returning from THRASH_setvideomode.
                self.clearColor = 0;
                self.surface.configureBlend(0); // RVA 22f8: (104,0).
                self.setAddressing(13, 0);      // RVA 2301: clamp both axes.
                self.setFog(14, 0);             // RVA 22e6: fog off.
            }
        }
        std::printf("[cpu-thrash-native-mode] ordinal=%u colors=%u aux=%u result=%u size=%ux%u pitch=%u rgbaBytes=%u depthBytes=%u\n",
                    mode, colors, aux, uint32_t(cpu.eax), self.surface.widthPixels(), self.surface.heightPixels(),
                    self.surface.pitchBytes(), self.surface.colorBytes(), self.surface.depthBytes());
        cpu.esp += 16;
    }

    static void nativeRestore(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 4) &&
                    self.textures.empty() && !self.arena.allocations(), "unsupported native THRASH_restore ownership");
        self.closeNativeMode();
        self.preparedMode.close();
        self.nativeDeviceSelected = false;
        self.getMemory<ModeTable>(self.modeTable()) = {};
        self.getMemory<uint32_t>(self.base() + 0x3c) = 0;
        self.getMemory<uint32_t>(self.base() + 0x40) = 0;
        cpu.eax = 1;
        cpu.esp += 4;
    }

    bool selectNativeTexture(uint32_t handle)
    {
        if (!surface.live() || nativeLfb.address()) return false;
        if (!handle) {
            selected = 0;
            return true;
        }
        const auto* texture = uploadedTexture(handle);
        if (!texture) return false;
        selected = handle;
        if (nativeTextureReports++ < 24)
            std::printf("[cpu-thrash-native-texture] descriptor=0x%x lod=%u format=%u bytes=%zu buffer=%u\n",
                        handle, texture->descriptor.large, texture->descriptor.format, texture->pixels.size(),
                        surface.currentBuffer());
        return true;
    }

    std::optional<LoadingVertex> indexedNativeVertex(uint32_t base, uint32_t indices, unsigned i)
    {
        const auto index = uint32_t(getMemory<uint32_t>(indices + 4 * i));
        const uint64_t address = uint64_t(base) + uint64_t(index) * sizeof(LoadingVertex);
        if (address > UINT32_MAX || !win32::MemMap::containsRange(uint32_t(address), sizeof(LoadingVertex)))
            return std::nullopt;
        const LoadingVertex vertex = getMemory<LoadingVertex>(uint32_t(address));
        return vertex;
    }

    void describeNativeMesh(x86::CPU& cpu, unsigned verticesPerElement)
    {
        if (!win32::MemMap::containsRange(cpu.esp, 16)) return;
        const auto n = argument(cpu, 0), base = argument(cpu, 1), indices = argument(cpu, 2);
        const auto clip = surface.clipRectangle();
        const auto depth = surface.currentDepthState();
        const auto blend = surface.blendFactors().value_or(std::array<uint32_t,4>{});
        const auto* texture = uploadedTexture(selected);
        const char* label = verticesPerElement == 2 ? "linemesh" : "quadmesh";
        std::printf("[cpu-native-%s] count=%u base=%x indices=%x clip=%d,%d,%d,%d texture=%x"
                    " lod=%u format=%u mask=%u buffer=%u depth=%u,%u,%u alphaGreater=%u alphaRef=%u"
                    " blend=%u,%u,%u,%u cull=%d clamp=%u fogOff=%u lfb=%u\n",
                    label, n, base, indices, clip.x, clip.y, clip.w, clip.h, selected,
                    texture ? unsigned(texture->descriptor.large) : 0, texture ? unsigned(texture->descriptor.format) : 0,
                    texture ? unsigned(texture->descriptor.mask) : 0, surface.currentBuffer(), depth[0], depth[1], depth[2],
                    unsigned(surface.usesGreaterAlphaTest()), unsigned(surface.getAlphaReference()),
                    blend[0], blend[1], blend[2], blend[3], int(surface.cullMode().value_or(~0u)),
                    unsigned(addressing == std::array{AddressMode::clampToEdge,AddressMode::clampToEdge}),
                    unsigned(fogMode == 0), unsigned(nativeLfb.address() != 0));
        if (!base || !indices || !n || n > 512 ||
            !win32::MemMap::containsRange(indices, 4 * verticesPerElement * n)) return;
        for (unsigned i = 0; i < std::min(verticesPerElement * n, 96u); ++i) {
            const uint32_t index = getMemory<uint32_t>(indices + i * 4);
            const auto vertex = indexedNativeVertex(base, indices, i);
            if (!vertex) {
                std::printf("[cpu-native-%s-unmapped] i=%u index=%u\n", label, i, index);
                return;
            }
            const auto& v = *vertex;
            std::printf("[cpu-native-%s-vertex] i=%u index=%u xy=%a,%a z=%a q=%a color=%08x st=%a,%a\n",
                        label, i, index, double(v.x), double(v.y), double(v.z), double(v.q), v.color, double(v.s), double(v.t));
        }
    }

    static void unsupportedNativeExport(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        const auto unknown = self.nativeUnsupportedExports.find(cpu.ip);
        if (cpu.ip == self.getMemory<uint32_t>(0x9ef930)) self.describeNativeMesh(cpu,4);
        if (cpu.ip == self.getMemory<uint32_t>(0x9ef90c)) self.describeNativeMesh(cpu,2);
        if (cpu.ip == self.getMemory<uint32_t>(0x9ef960) && win32::MemMap::containsRange(cpu.esp, 12)) {
            const auto n = self.argument(cpu, 0), base = self.argument(cpu, 1);
            const auto clip = self.surface.clipRectangle();
            const auto depth = self.surface.currentDepthState();
            std::printf("[cpu-native-trifan] count=%u base=%x texture=%x clip=%d,%d,%d,%d depth=%u,%u,%u\n",
                        n, base, self.selected, clip.x, clip.y, clip.w, clip.h, depth[0], depth[1], depth[2]);
            if (n > 0 && n <= 30 && base && win32::MemMap::containsRange(base, (n + 2) * sizeof(LoadingVertex))) {
                for (unsigned i = 0; i < n + 2; ++i) {
                    const LoadingVertex v = self.getMemory<LoadingVertex>(base + uint32_t(i * sizeof(LoadingVertex)));
                    std::printf("[cpu-native-trifan-vertex] i=%u xy=%a,%a z=%a q=%a color=%08x st=%a,%a\n",
                                i, double(v.x), double(v.y), double(v.z), double(v.q), v.color, double(v.s), double(v.t));
                }
            }
        }
        const auto count = cpu.ip == self.getMemory<uint32_t>(0x9ef94c) ? 4u :
                           cpu.ip == self.getMemory<uint32_t>(0x9ef974) ? 3u :
                           cpu.ip == self.getMemory<uint32_t>(0x9ef928) ? 2u : 0u;
        if (count && win32::MemMap::containsRange(cpu.esp, 4 * (count + 1))) {
            std::printf("[cpu-thrash-native-draw-boundary] count=%u texture=0x%x buffer=%u\n",
                        count, self.selected, self.surface.currentBuffer());
            if (count == 4) {
                const auto* texture = self.uploadedTexture(self.selected);
                const auto clip = self.surface.clipRectangle();
                const auto depth = self.surface.currentDepthState();
                const auto blend = self.surface.blendFactors().value_or(std::array<uint32_t,4>{});
                const auto address = self.addressing.value_or(std::array<AddressMode,2>{});
                std::printf("[cpu-thrash-native-quad-state] live=%u lod=%u:%u format=%u aspect=%u mask=%u bytes=%zu"
                            " clip=%d,%d,%d,%d depth=%u,%u,%u blend=%u,%u,%u,%u alphaGreater=%u"
                            " alphaRef=%u cull=%d addressing=%d,%d fog=%d lfb=%u\n",
                            unsigned(texture != nullptr), texture ? unsigned(texture->descriptor.small) : 0,
                            texture ? unsigned(texture->descriptor.large) : 0,
                            texture ? unsigned(texture->descriptor.format) : 0,
                            texture ? unsigned(texture->descriptor.aspect) : 0,
                            texture ? unsigned(texture->descriptor.mask) : 0, texture ? texture->pixels.size() : 0,
                            clip.x, clip.y, clip.w, clip.h, depth[0], depth[1], depth[2],
                            blend[0], blend[1], blend[2], blend[3], unsigned(self.surface.usesGreaterAlphaTest()),
                            unsigned(self.surface.getAlphaReference()), int(self.surface.cullMode().value_or(~0u)),
                            self.addressing ? int(address[0]) : -1, self.addressing ? int(address[1]) : -1,
                            self.fogMode ? int(*self.fogMode) : -1, unsigned(self.nativeLfb.address() != 0));
            }
            if (count == 2) {
                const auto clip = self.surface.clipRectangle();
                const auto depth = self.surface.currentDepthState();
                const auto blend = self.surface.blendFactors();
                const auto cull = self.surface.cullMode();
                const uint32_t returnPC = self.getMemory<uint32_t>(cpu.esp);
                std::printf("[cpu-thrash-native-line-state] returnPC=0x%x size=%ux%u clip=%d,%d,%d,%d"
                            " depthMode=%u depthFunc=%u depthWrite=%u blendKnown=%u blend=%u,%u,%u,%u"
                            " cull=%d fogOff=%u alphaGreater=%u alphaRef=%u lfbActive=%u\n",
                            returnPC, self.surface.widthPixels(), self.surface.heightPixels(),
                            clip.x, clip.y, clip.w, clip.h, depth[0], depth[1], depth[2], unsigned(blend.has_value()),
                            blend ? (*blend)[0] : 0, blend ? (*blend)[1] : 0, blend ? (*blend)[2] : 0, blend ? (*blend)[3] : 0,
                            cull ? int(*cull) : -1, unsigned(self.fogMode == 0),
                            unsigned(self.surface.usesGreaterAlphaTest()), unsigned(self.surface.getAlphaReference()),
                            unsigned(self.nativeLfb.address() != 0));
            }
            for (unsigned i = 0; i < count; ++i) {
                const auto pointer = self.argument(cpu, i);
                if (!win32::MemMap::containsRange(pointer, sizeof(LoadingVertex))) {
                    if (count == 2) std::printf("[cpu-thrash-native-line-vertex] i=%u mapped=0\n", i);
                    continue;
                }
                const LoadingVertex v = self.getMemory<LoadingVertex>(pointer);
                if (count == 2) {
                    std::printf("[cpu-thrash-native-line-vertex] i=%u mapped=1 xy=%a,%a z=%a q=%a"
                                " argb=%08x st=%a,%a secondary=%08x\n", i, double(v.x), double(v.y),
                                double(v.z), double(v.q), v.color, double(v.s), double(v.t), v.secondary);
                    continue;
                }
                std::printf("[cpu-thrash-native-draw-vertex] i=%u xy=%g,%g z=%g q=%g argb=%08x st=%g,%g\n",
                            i, double(v.x), double(v.y), double(v.z), double(v.q), v.color,
                            double(v.s), double(v.t));
            }
        }
        const char* contract = count == 4 ? "_THRASH_drawquad@16 outside audited CPU rectangles" :
                               unknown == self.nativeUnsupportedExports.end() ?
                                   "unknown CPU THRASH entry" : unknown->second;
        self.nativeBoundary(app, cpu, contract);
    }

    static void nativeDrawLine(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        if (!self.nativeLfb.address() && !self.selected && self.fogMode == 0 &&
            win32::MemMap::containsRange(cpu.esp, 12)) {
            const auto a = self.argument(cpu, 0), b = self.argument(cpu, 1);
            if (a && b && win32::MemMap::containsRange(a, sizeof(LoadingVertex)) &&
                win32::MemMap::containsRange(b, sizeof(LoadingVertex)) &&
                (self.surface.drawOpaqueAxisLine(self.getMemory<LoadingVertex>(a), self.getMemory<LoadingVertex>(b),
                                                 resultsFadeLineCpu == &cpu)
#ifdef SERVER_2A_AUTHORITY
                 || (renderingOriginalFrontend && self.getMemory<uint32_t>(0x6fd3b0) == 1
                     && self.surface.drawOpaqueMenuGradient(self.getMemory<LoadingVertex>(a),
                                                           self.getMemory<LoadingVertex>(b)))
#endif
                )) {
                cpu.esp += 12; // Modern's void export uses ret 8.
                return;
            }
        }
        unsupportedNativeExport(app, cpu);
    }

    const Texture* glyphTexture(uint32_t handle)
    {
        const auto* texture = uploadedTexture(handle);
        if (!texture || texture->descriptor.small != 8 || texture->descriptor.large != 8 ||
            texture->descriptor.aspect != 0 ||
            (texture->descriptor.format != 11 && texture->descriptor.format != 12) ||
            texture->descriptor.mask != 3)
            return nullptr;
        return texture;
    }

    static void nativeDrawQuadMesh(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        constexpr unsigned maxQuads = 512;
        if (!win32::MemMap::containsRange(cpu.esp, 16) || self.nativeLfb.address() ||
            self.fogMode != 0 || !self.addressing) return unsupportedNativeExport(app, cpu);
        const auto n = self.argument(cpu, 0), base = self.argument(cpu, 1), indices = self.argument(cpu, 2);
        const auto* texture = self.glyphTexture(self.selected);
        if (!n || n > maxQuads || !base || !indices || !win32::MemMap::containsRange(indices, n * 16))
            return unsupportedNativeExport(app, cpu);
        if (self.selected && !texture) return unsupportedNativeExport(app, cpu);

        std::array<std::array<LoadingVertex,4>,maxQuads> quads;
        for (unsigned i = 0; i < 4 * n; ++i) {
            const auto vertex = self.indexedNativeVertex(base, indices, i);
            if (!vertex) return unsupportedNativeExport(app, cpu);
            quads[i / 4][i % 4] = *vertex;
        }
        const bool rendered = self.selected
            ? self.surface.drawGlyphBatch(quads.data(), n, texture->pixels.data(), texture->pixels.size(),
                                          texture->descriptor.format)
            : self.surface.drawNativeColorBatch(quads.data(), n);
        if (!rendered) return unsupportedNativeExport(app, cpu);
        if (self.nativeGlyphReports++ < 8)
            std::printf("[cpu-native-quadmesh-drawn] count=%u buffer=%u descriptor=%x\n",
                        n, self.surface.currentBuffer(), self.selected);
        cpu.esp += 16; // Modern's void export uses ret 12.
    }

    static void nativeDrawLineMesh(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        constexpr unsigned maxLines = 512;
        if (self.nativeLfb.address() || self.selected || self.fogMode != 0 ||
            !win32::MemMap::containsRange(cpu.esp, 16)) return unsupportedNativeExport(app, cpu);
        const auto n = self.argument(cpu, 0), base = self.argument(cpu, 1), indices = self.argument(cpu, 2);
        if (!n || n > maxLines || !base || !indices || !win32::MemMap::containsRange(indices, n * 8))
            return unsupportedNativeExport(app, cpu);
        std::array<LoadingSurface::AxisLine,maxLines> lines;
        for (unsigned i = 0; i < 2 * n; ++i) {
            const auto vertex = self.indexedNativeVertex(base, indices, i);
            if (!vertex) return unsupportedNativeExport(app, cpu);
            lines[i / 2][i % 2] = *vertex;
        }
        if (!self.surface.drawOpaqueAxisBatch(lines.data(), n))
            return unsupportedNativeExport(app, cpu);
        static unsigned reports = 0;
        if (reports++ < 4)
            std::printf("[cpu-native-linemesh-drawn] count=%u buffer=%u\n", n, self.surface.currentBuffer());
        cpu.esp += 16; // Modern RVA 0x40a9 returns with ret 12.
    }
#endif
#ifdef SERVER_1B_FRD_SFX
    enum class AddressMode { repeat, clampToEdge };
    std::optional<std::array<AddressMode, 2>> addressing;
    std::optional<uint32_t> fogMode;
    LoadingSurface surface;
    uint32_t clearColor = 0;
    uint32_t selected = 0;
    unsigned submittedTiles = 0;
    void (*windowBoundary)(win32::WinApplication*, x86::CPU&, const char*) = nullptr;
#endif

    uint32_t base() const { return provider->getBlockStart(); }
    uint32_t entry(size_t index) const { return base() + 0x100 + 4 * index; }

    static uint32_t toGlide(uint32_t format)
    {
        if (format == 3) return 11;
        if (argb4444 && format == 7) return 12;
        return 0;
    }

    static uint32_t digest(const uint8_t* bytes, size_t count)
    {
        uint32_t hash = 2166136261u;
        for (size_t i = 0; i < count; ++i) hash = (hash ^ bytes[i]) * 16777619u;
        return hash;
    }

    void expect(x86::CPU& cpu, bool ok, const char* reason)
    {
        if (!ok) headless::unavailable(this, cpu, reason);
    }

    void reject(x86::CPU& cpu, uint32_t stackBytes, const char* reason)
    {
        std::printf("[cpu-thrash-reject] %s\n", reason);
        if (loading) headless::unavailable(this, cpu, reason);
        cpu.eax = 0;
        cpu.esp += stackBytes + 4;
    }

    uint32_t argument(const x86::CPU& cpu, unsigned index)
    {
        return getMemory<uint32_t>(cpu.esp + 4 + 4 * index);
    }

    static void about(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
#ifdef SERVER_1B_LIVE_IPX
        if (self.nativeModule) {
            self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 4), "unmapped native THRASH_about stack");
            std::printf("[cpu-thrash-native-about] descriptor=0x%x size=0x%x modes=%u esp=0x%x\n",
                self.base(), uint32_t(self.getMemory<uint32_t>(self.base() + 8)),
                uint32_t(self.getMemory<uint32_t>(self.base() + 0x3c)), uint32_t(cpu.esp));
        }
#endif
        cpu.eax = self.base();
        cpu.esp += 4;
    }

    static void allocate(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 24), "unmapped THRASH_talloc stack");
        const auto edge = self.argument(cpu, 0), height = self.argument(cpu, 1);
        const auto format = self.argument(cpu, 2), mode = self.argument(cpu, 3), mips = self.argument(cpu, 4);
        const auto glideFormat = toGlide(format);
        if (self.textures.empty() || !glideFormat || mode || mips)
            std::printf("[cpu-thrash-talloc] loading=%d width=%u height=%u format=%u mode=%u smaller=%u\n",
                        self.loading, edge, height, format, mode, mips);
        if (edge < minEdge || edge > maxEdge || edge != height || (edge & (edge - 1)) ||
            !glideFormat || mode || mips)
            return self.reject(cpu, 20, "unsupported THRASH_talloc shape or format");

        const auto lod = uint32_t(__builtin_ctz(edge));
        const auto length = driver_glide3::TextureArena::bytes(lod, lod, 0, glideFormat);
        self.expect(cpu, bool(length), "THRASH_talloc size calculation");
        constexpr uint32_t bankBytes = 0x200000;
        const auto nextBank = (self.cursor & ~(bankBytes - 1)) + bankBytes;
        const auto start = self.cursor + *length <= nextBank ? self.cursor : nextBank;
        if (!self.arena.reserve(start, *length))
            return self.reject(cpu, 20, "CPU TMU range exhausted");
        std::unique_ptr<win32::MemMap> mapping(win32::MemMap::tryAllocate(sizeof(Descriptor)));
        if (!mapping) {
            self.arena.release(start);
            return self.reject(cpu, 20, "CPU texture guest descriptor allocation failed");
        }
        const auto address = mapping->getBlockStart();
        const Descriptor descriptor{lod, lod, 0, glideFormat, 0, start, 3, self.head};
        self.getMemory<Descriptor>(address) = descriptor;
        self.textures.emplace(address, Texture{std::move(mapping), descriptor, std::vector<uint8_t>(2 * edge * edge)});
        self.head = address;
        self.cursor = start + *length;
        cpu.eax = address;
        cpu.esp += 24;
    }

    static void update(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 16), "unmapped THRASH_tupdate stack");
        const auto address = self.argument(cpu, 0), source = self.argument(cpu, 1), palette = self.argument(cpu, 2);
        const auto texture = self.textures.find(address);
        if (texture == self.textures.end() || !source || palette)
            return self.reject(cpu, 12, "invalid THRASH_tupdate descriptor, source or palette");
        auto& resource = texture->second;
        if (!win32::MemMap::containsRange(source, resource.pixels.size()) ||
            std::memcmp(&self.getMemory<uint8_t>(address), &resource.descriptor, sizeof(Descriptor)))
            return self.reject(cpu, 12, "unmapped THRASH_tupdate payload or inconsistent descriptor");

        const auto* input = &self.getMemory<uint8_t>(source);
        std::memcpy(resource.pixels.data(), input, resource.pixels.size());
        resource.descriptor.data = source; // Native ABI records provenance. The copy owns the bytes.
        self.getMemory<Descriptor>(address) = resource.descriptor;
        resource.uploaded = true;
        ++self.uploads;
        if (self.uploads == 1)
            std::printf("[cpu-thrash-tupdate] loading=%d descriptor=0x%x start=%u lod=%u glideFormat=%u"
                        " bytes=%zu fnv1a=%08x\n", self.loading, address, resource.descriptor.start,
                        resource.descriptor.large, resource.descriptor.format, resource.pixels.size(),
                        digest(resource.pixels.data(), resource.pixels.size()));
        cpu.eax = address;
        cpu.esp += 16;
    }

    static void reset(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
#ifdef SERVER_1B_FRD_SFX
        if (self.selected) std::printf("[cpu-loading-texture-retired] descriptor=0x%x by=treset\n", self.selected);
        self.selected = 0;
#endif
        const auto released = self.textures.size();
        self.textures.clear();
        self.arena.clear();
        self.head = self.cursor = self.uploads = 0;
        std::printf("[cpu-thrash-treset] released=%zu live=%zu ranges=%zu\n",
                    released, self.textures.size(), self.arena.allocations());
        cpu.eax = 1;
        cpu.esp += 4;
    }

    static void drawing(win32::WinApplication* app, x86::CPU& cpu)
    {
#ifdef SERVER_1B_FRD_SFX
        auto& self = *static_cast<CpuTextureApp*>(app);
        if (self.windowBoundary) {
            self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 8), "unmapped THRASH_settexture stack");
            if (!self.selectTexture(self.argument(cpu, 0))) {
                if (self.loading) self.windowBoundary(app, cpu, "unsupported CPU Loading texture selection");
                return self.reject(cpu, 4, "unsupported CPU Loading texture selection");
            }
            cpu.eax = 1;
            cpu.esp += 8;
            return;
        }
#endif
        headless::unavailable(app, cpu, "THRASH_settexture requires drawing support");
    }

#ifdef SERVER_1B_FRD_SFX
    static constexpr uint32_t tileEdge = 256, tilePitch = tileEdge * 2;

    const Texture* uploadedTexture(uint32_t handle)
    {
        const auto it = textures.find(handle);
        if (it == textures.end() || !it->second.uploaded || !win32::MemMap::containsRange(handle, sizeof(Descriptor)) ||
            std::memcmp(&getMemory<uint8_t>(handle), &it->second.descriptor, sizeof(Descriptor))) return nullptr;
        return &it->second;
    }

    const Texture* loadingTile(uint32_t handle)
    {
        const auto* tex = uploadedTexture(handle);
        if (!tex) return nullptr;
        const auto& desc = tex->descriptor;
        if (desc.small != 8 || desc.large != 8 || desc.aspect != 0 || desc.format != 11 || desc.mask != 3 ||
            tex->pixels.size() != tilePitch * tileEdge) return nullptr;
        return tex;
    }

    bool selectTexture(uint32_t handle)
    {
        if (!surface.live()) return false;
        const auto* tex = handle ? loadingTile(handle) : nullptr;
        if (handle && !tex) return false;
        selected = handle;
        if (tex && loading) {
            std::printf("[cpu-loading-texture] descriptor=0x%x edge=%u pitch=%u start=%u mask=%u bytes=%zu fnv1a=%08x\n",
                        selected, tileEdge, tilePitch, tex->descriptor.start, tex->descriptor.mask, tex->pixels.size(),
                        digest(tex->pixels.data(), tex->pixels.size()));
        }
        return true;
    }

    template<unsigned vertexCount>
    static void loadingDraw(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 4 * (1 + vertexCount)), "unmapped THRASH Loading draw stack");
        std::array<LoadingVertex,vertexCount> vertices{};
        for (unsigned i = 0; i < vertexCount; ++i) {
            const auto p = self.argument(cpu, i);
            self.expect(cpu, win32::MemMap::containsRange(p, sizeof(LoadingVertex)), "unmapped THRASH Loading vertex");
            vertices[i] = self.getMemory<LoadingVertex>(p);
        }
        const auto* tex = self.loadingTile(self.selected);
        if constexpr (vertexCount == 4) {
            constexpr std::array clamp{AddressMode::clampToEdge, AddressMode::clampToEdge};
#ifdef SERVER_1B_LIVE_IPX
            if (self.nativeModule) {
                const auto* nativeTexture = self.uploadedTexture(self.selected);
                unsigned edge = 0;
                if (nativeTexture) {
                    const auto& desc = nativeTexture->descriptor;
                    if (desc.large <= 8 && desc.small == desc.large && desc.aspect == 0 &&
                        desc.format == 11 && desc.mask == 3)
                        edge = 1u << desc.large;
                }
                const bool ready = !self.nativeLfb.address() && self.fogMode == 0 &&
                                   (!self.selected || self.addressing == clamp);
                bool drawn = ready && (self.selected == 0 ? self.surface.drawNativeColorRect(vertices) :
                    edge && nativeTexture->pixels.size() == 2 * edge * edge &&
                    self.surface.drawLoadingTile(vertices, nativeTexture->pixels.data(), edge, 2 * edge));
                const bool frontend = renderingOriginalFrontend && app->executionContextHeld(cpu);
                if (!drawn && ready && nativeTexture && frontend) {
                    const auto& desc = nativeTexture->descriptor;
                    drawn = desc.large == 6 && desc.small == 6 && desc.aspect == 0 &&
                        desc.format == 12 && desc.mask == 3 &&
                        self.surface.drawMenuTile(vertices, nativeTexture->pixels.data(), nativeTexture->pixels.size());
                    if (drawn && self.nativeFrontendReports++ < 8)
                        std::printf("[cpu-native-menu-tile] descriptor=%x vertexAlpha=%u buffer=%u\n",
                                    self.selected, unsigned(vertices[0].color >> 24), self.surface.currentBuffer());
                }
                const bool pauseView = observingWorldView && uint32_t(self.getMemory<uint32_t>(0x7d36a0)) == 1;
                if (!drawn && ready && nativeTexture && (pauseView || frontend)) {
                    const auto& desc = nativeTexture->descriptor;
                    drawn = desc.large == 8 && desc.small == 8 && desc.aspect == 0 && desc.mask == 3 &&
                        self.surface.drawGlyphBatch(&vertices, 1, nativeTexture->pixels.data(),
                                                    nativeTexture->pixels.size(), desc.format, true);
                    if (drawn && frontend && self.nativeFrontendReports++ < 8)
                        std::printf("[cpu-native-frontend-glyph] descriptor=%x format=%u buffer=%u\n",
                                    self.selected, unsigned(desc.format), self.surface.currentBuffer());
                    if (drawn && pauseView && self.nativePauseGlyphReports++ < 4)
                        std::printf("[cpu-native-pause-glyph] descriptor=%x format=%u buffer=%u\n",
                                    self.selected, unsigned(desc.format), self.surface.currentBuffer());
                }
                if (drawn) {
                    if (!self.selected && self.nativeColorReports++ < 12) {
                        const auto& a = vertices[0];
                        const auto& b = vertices[1];
                        const auto pixel = self.surface.pixelAt(self.surface.currentBuffer(),
                                                                unsigned(a.x), unsigned(a.y));
                        if (pixel)
                            std::printf("[cpu-thrash-native-color-quad] argb=%08x:%08x first=%u,%u,%u,%u\n",
                                        a.color, b.color, unsigned((*pixel)[0]), unsigned((*pixel)[1]),
                                        unsigned((*pixel)[2]), unsigned((*pixel)[3]));
                    }
                    if (++self.nativeTiles <= 8) {
                        const auto& a = vertices[0];
                        const auto& c = vertices[2];
                        std::printf("[cpu-thrash-native-tile] draw=%u texture=0x%x edge=%u buffer=%u rect=%g,%g,%g,%g\n",
                                    self.nativeTiles, self.selected, edge, self.surface.currentBuffer(),
                                    double(a.x), double(a.y), double(c.x), double(c.y));
                    }
                    cpu.esp += 20;
                    return;
                }
                self.unsupportedNativeExport(app, cpu);
                return;
            }
#endif
            if (loadingSlideTile && tex && self.fogMode == 0 && self.addressing == clamp) {
                const bool first = self.submittedTiles == 0;
                if (first && !self.surface.uniform(self.surface.currentBuffer(), {0,0,0,0}))
                    self.windowBoundary(app, cpu, "first Loading tile destination is not the cleared surface");
                if (self.surface.drawLoadingTile(vertices, tex->pixels.data(), tileEdge, tilePitch)) {
                    ++self.submittedTiles;
                    const auto& a = vertices[0];
                    const auto& c = vertices[2];
                    std::printf("[cpu-loading-slide-tile] draw=%u descriptor=0x%x target=%u rect=%g,%g,%g,%g z=%a q=%a uv=%g,%g:%g,%g\n",
                                self.submittedTiles, self.selected, self.surface.currentBuffer(), double(a.x), double(a.y),
                                double(c.x), double(c.y), double(a.z), double(a.q), double(a.s), double(a.t), double(c.s), double(c.t));
                    if (first) EM_ASM({ Module['loadingTileOracle']($0,$1,$2,$3,$4,$5,$6,$7,$8,$9,$10); }, tex->pixels.data(),
                                      self.surface.currentPixels(), self.surface.pitchBytes(),
                                      a.x, a.y, c.x, c.y, a.s, a.t, c.s, c.t);
                    cpu.esp += 20; // Modern drawquad has no return value and pops all four pointers.
                    return;
                }
            }
        }
        std::printf("[cpu-loading-draw] vertices=%u source=0x%x live=%d\n",
                    vertexCount, self.selected, tex != nullptr);
        for (unsigned i = 0; i < vertexCount; ++i) {
            const auto& v = vertices[i];
            std::printf("[cpu-loading-vertex] i=%u xy=%g,%g z=%g q=%g colors=%08x,%08x st=%g,%g\n",
                        i, double(v.x), double(v.y), double(v.z), double(v.q), v.color, v.secondary, double(v.s), double(v.t));
        }
        self.windowBoundary(app, cpu, "THRASH draw outside audited Loading slide rectangles");
    }

    bool setAddressing(uint32_t key, uint32_t value)
    {
        if (key != 13 || value > 1) return false;
        const auto mode = value == 0 ? AddressMode::clampToEdge : AddressMode::repeat;
        addressing = std::array{mode, mode};
        return true;
    }

    bool setFog(uint32_t key, uint32_t value)
    {
        if (key != 14 || value != 0) return false;
        fogMode = 0;
        return true;
    }

    static void setState(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 12), "unmapped THRASH_setstate stack");
        const auto key = self.argument(cpu, 0), value = self.argument(cpu, 1);
#ifdef SERVER_1B_LIVE_IPX
        if (self.nativeModule && key == 31 && value == 0x68) {
            // Modern dispatch 2c6d..2c70 goes to 2ae7 for selector 31.
            // EA ignores EAX at 4f84dd and tests the descriptor from about.
            std::printf("[cpu-thrash-native-setstate] key=31 value=104 eax=0 esp=0x%x\n", uint32_t(cpu.esp));
            cpu.eax = 0;
            cpu.esp += 12;
            return;
        }
        if (self.nativeModule && (key == 18 || key == 25 || key == 19)) {
            self.expect(cpu, self.setNativeStartupState(key, value), "unsupported CPU THRASH startup state");
            std::printf("[cpu-thrash-native-startup] key=%u value=0x%x eax=1\n", key, value);
            cpu.eax = 1;
            cpu.esp += 12;
            return;
        }
        if (self.nativeModule && key == 1 && self.selectNativeTexture(value)) {
            cpu.eax = 1;
            cpu.esp += 12;
            return;
        }
        if (self.nativeModule &&
            ((key == 10 && self.surface.configureNativeAlphaTest(value)) ||
             (key == 2 && value == 0 && self.surface.configureNativeCullOff()))) {
            if (key == 10)
                std::printf("[cpu-thrash-native-alpha] key=10 value=2 chromakey=off function=greater ref=%u eax=1\n",
                            unsigned(self.surface.getAlphaReference()));
            else if (traceViewState())
                std::puts("[cpu-thrash-native-cull] key=2 value=0 cull=off eax=1");
            cpu.eax = 1;
            cpu.esp += 12;
            return;
        }
#endif
        if (key == 1 && self.windowBoundary) {
            if (!self.selectTexture(value)) {
                if (self.loading) self.windowBoundary(app, cpu, "unsupported CPU Loading texture selection");
                return self.reject(cpu, 8, "unsupported CPU Loading texture selection");
            }
            if (!value && self.loading) std::puts("[cpu-loading-texture-detached] by=setstate");
        } else if (self.setAddressing(key, value)) {
            if (traceViewState())
                std::printf("[cpu-thrash-setstate] loading=%d key=%u value=%u tmu=0 clampS=%d clampT=%d\n",
                        self.loading, key, value, (*self.addressing)[0] == AddressMode::clampToEdge,
                        (*self.addressing)[1] == AddressMode::clampToEdge);
        } else if (key == 2 && self.surface.configureCull(value)) {
            std::printf("[cpu-loading-cull] key=2 value=%u mode=%u eax=1\n", value, *self.surface.cullMode());
        } else if (key == 104 && self.surface.configureBlend(value)) {
            if (traceViewState()) {
                const auto [rgbSrc, rgbDst, alphaSrc, alphaDst] = *self.surface.blendFactors();
                std::printf("[cpu-loading-blend] key=104 value=%u factors=%u,%u,%u,%u eax=1\n",
                            value, rgbSrc, rgbDst, alphaSrc, alphaDst);
            }
        } else if (key == 3 && self.surface.live()) {
            self.clearColor = value; // Modern RVA 0x2eec. Clear passes alpha 0 separately.
        } else if (key == 4 && self.surface.configureDepth(value)) {
            if (traceViewState())
                std::printf("[cpu-loading-depth] key=4 value=%u func=%s write=%u\n", value,
                            value ? "LEQUAL" : "ALWAYS", value);
        } else if (self.setFog(key, value) || (key == 21 && value == 0 && self.surface.live() && self.setFog(14,0))) {
            // Modern key 21, row zero, shares the grFogMode(0) body at RVA 0x2ca3.
            if (traceViewState())
                std::printf("[cpu-thrash-fog] loading=%d key=%u value=%u mode=%u eax=1\n",
                            self.loading, key, value, *self.fogMode);
        } else if (key == 706 && value == 1 && self.surface.live()) {
            // Modern dispatch reaches 0x2ae7 and returns unsupported without changing state.
            std::puts("[cpu-loading-modern-reject] key=706 value=1 eax=0");
            cpu.eax = 0;
            cpu.esp += 12;
            return;
        } else {
            std::printf("[cpu-thrash-state-reject] key=%u value=%u\n", key, value);
#ifdef SERVER_1B_LIVE_IPX
            if (self.nativeModule) self.nativeBoundary(app, cpu, "THRASH_setstate outside the audited CPU states");
#endif
            if (self.windowBoundary)
                self.windowBoundary(app, cpu, "THRASH_setstate outside the audited CPU Loading states");
            headless::unavailable(app, cpu, "THRASH_setstate state outside CPU addressing and fog-off subset");
        }
        cpu.eax = 1; // The supported Modern setter branches return 1 with ret 8.
        cpu.esp += 12;
    }

    static void videoMode(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 16), "unmapped THRASH_setvideomode stack");
        const auto mode = self.argument(cpu, 0), colors = self.argument(cpu, 1), aux = self.argument(cpu, 2);
        if (mode == 0 && colors == 0 && aux == 0) {
            self.selected = 0;
            self.surface.close();
            cpu.eax = 0; // Modern's close-only request.
        } else if (mode == 1 && colors == 2 && aux == 1 && self.textures.empty() &&
                   !self.arena.allocations()) {
            if (self.loading) {
                self.expect(cpu, self.surface.widthPixels() == 640 && self.surface.heightPixels() == 480 &&
                            self.surface.presents == 3 && self.surface.clears == 2 &&
                            self.surface.uniform(0,{0,0,0,0}) && self.surface.uniform(1,{0,0,0,0}) &&
                            self.surface.depthCleared(), "original pre-mode CPU flush/flip/clear sequence");
                std::puts("[cpu-loading-native-prefix] menu=640x480 clears=2 flips=3");
            }
            cpu.eax = self.surface.open(LoadingSurface::width, LoadingSurface::height);
        } else {
            self.reject(cpu, 12, "unsupported CPU Loading mode or live texture context");
            return;
        }
        std::printf("[cpu-loading-setvideomode] mode=%u colors=%u aux=%u result=%u size=%ux%u pitch=%u\n",
                    mode, colors, aux, uint32_t(cpu.eax), self.surface.widthPixels(),
                    self.surface.heightPixels(), self.surface.pitchBytes());
        cpu.esp += 16;
    }

    static void selectWindow(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 8), "unmapped CPU THRASH_window stack");
        const auto target = self.argument(cpu, 0);
        self.expect(cpu, self.surface.select(target), "unsupported CPU THRASH_window target");
#ifdef SERVER_1B_LIVE_IPX
        if (self.nativeModule && traceViewState())
            std::printf("[cpu-thrash-native-window] arg=%u buffer=%u eax=1\n",
                        target, self.surface.currentBuffer());
#endif
        cpu.eax = 1;
        cpu.esp += 8;
    }

    static void clipWindow(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        self.expect(cpu, win32::MemMap::containsRange(cpu.esp, 20), "unmapped THRASH_clip stack");
        const auto l = self.argument(cpu,0), t = self.argument(cpu,1);
        const auto r = self.argument(cpu,2), b = self.argument(cpu,3);
        if (!self.surface.setClip(l,t,r,b)) {
#ifdef SERVER_1B_LIVE_IPX
#ifdef NFS_NETIPX17B
            if (self.nativeModule)
                std::fprintf(stderr, "[ipx17b-clip-boundary] rect=%u,%u,%u,%u buffer=%u nativeBounds=%u,%u defaultView=%u,%u,%u,%u\n",
                             l,t,r,b,self.surface.currentBuffer(),
                             unsigned(app->getMemory<uint32_t>(0x7cda68)),
                             unsigned(app->getMemory<uint32_t>(0x7cda6c)),
                             unsigned(app->getMemory<uint32_t>(0x7cdad0)),
                             unsigned(app->getMemory<uint32_t>(0x7cdad4)),
                             unsigned(app->getMemory<uint32_t>(0x7cdad8)),
                             unsigned(app->getMemory<uint32_t>(0x7cdadc)));
#endif
            if (self.nativeModule) self.nativeBoundary(app, cpu, "unsupported native CPU THRASH clip rectangle");
#endif
            if (self.windowBoundary) self.windowBoundary(app, cpu, "unsupported CPU Loading clip rectangle");
            self.expect(cpu, false, "unsupported CPU Loading clip rectangle");
        }
#ifdef SERVER_1B_LIVE_IPX
        if (self.nativeModule) {
            if (traceViewState())
                std::printf("[cpu-thrash-native-clip] rect=%u,%u,%u,%u buffer=%u eax=1\n",
                            l,t,r,b,self.surface.currentBuffer());
        } else
#endif
            std::printf("[cpu-loading-clip] rect=%u,%u,%u,%u\n", l,t,r,b);
        cpu.eax = 1;
        cpu.esp += 20;
    }

    static void clearWindow(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
#ifdef SERVER_1B_LIVE_IPX
        if (self.nativeModule && self.nativeLfb.address())
            self.nativeBoundary(app, cpu, "native THRASH clear with active LFB");
#endif
        self.expect(cpu, self.surface.clear(self.clearColor), "CPU Loading color and depth clear");
#ifdef SERVER_1B_LIVE_IPX
        if (self.nativeModule && self.surface.clears <= 4) {
            const auto rect = self.surface.clipRectangle();
            std::printf("[cpu-thrash-native-clear] nth=%u buffer=%u rect=%d,%d,%d,%d argb=0x%08x\n",
                        self.surface.clears, self.surface.currentBuffer(), rect.x, rect.y,
                        rect.x + rect.w, rect.y + rect.h, self.clearColor);
        }
#endif
        cpu.esp += 4;
    }

    static void flipWindow(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
#ifdef SERVER_1B_LIVE_IPX
        if (self.nativeModule && self.nativeLfb.address())
            self.nativeBoundary(app, cpu, "native THRASH pageflip with active LFB");
#endif
        self.expect(cpu, self.surface.flip(), "CPU Loading pageflip requires front and back images");
#ifdef SERVER_2A_AUTHORITY
        if (server_2a::menuShot.load(std::memory_order_acquire) == 1 &&
            self.surface.widthPixels() == 640 && self.surface.heightPixels() == 480 &&
            self.getMemory<uint32_t>(0x7d3684) == 0) {
            auto* output = server_2a::menuPixels;
            for (unsigned y = 0; y < 480; ++y)
                for (unsigned x = 0; x < 640; ++x) {
                    const auto pixel = self.surface.pixelAt(0,x,y);
                    if (!pixel) return unsupportedNativeExport(app,cpu);
                    for (unsigned channel = 0; channel < 3; ++channel) *output++ = (*pixel)[channel];
                }
            const uint32_t page = self.getMemory<uint32_t>(0x559230);
            const unsigned selected = win32::MemMap::containsRange(page,0x1c) ?
                unsigned(self.getMemory<uint16_t>(page+0x1a)) : 0;
            std::printf("[server-2a-native-menu] page=%x selected=%u mode=%u\n",
                        page, selected, uint32_t(self.getMemory<uint32_t>(0x6fd3b0)));
            server_2a::menuShot.store(2,std::memory_order_release);
        }
#endif
#ifdef SERVER_1B_LIVE_IPX
        if (self.nativeModule && self.surface.presents <= 4) {
            const auto rgba = self.surface.pixelAt(0, 0, 0);
            self.expect(cpu, bool(rgba), "missing native CPU THRASH front buffer after swap");
            std::printf("[cpu-thrash-native-flip] nth=%u front00=%u,%u,%u,%u\n", self.surface.presents,
                        unsigned((*rgba)[0]), unsigned((*rgba)[1]), unsigned((*rgba)[2]), unsigned((*rgba)[3]));
        }
#endif
        if (self.submittedTiles) {
            const auto rgba = self.surface.pixelAt(0, 372, 161);
            self.expect(cpu, bool(rgba), "missing CPU Loading front buffer");
            std::printf("[cpu-loading-slide-present] tiles=%u presents=%u front372x161=%u,%u,%u,%u\n",
                        self.submittedTiles, self.surface.presents, unsigned((*rgba)[0]), unsigned((*rgba)[1]),
                        unsigned((*rgba)[2]), unsigned((*rgba)[3]));
        }
        cpu.esp += 4;
    }

    static void flushWindow(win32::WinApplication*, x86::CPU& cpu)
    {
        cpu.esp += 4; // Modern RVA 0x2880 is a bare RET. CPU operations are synchronous.
    }

#ifdef SERVER_1B_LIVE_IPX
    static void nativeSync(win32::WinApplication* app, x86::CPU& cpu)
    {
        auto& self = *static_cast<CpuTextureApp*>(app);
        if (!win32::MemMap::containsRange(cpu.esp, 8) || self.argument(cpu, 0) != 0 ||
            !app->executionContextHeld(cpu) || !self.surface.live() || self.nativeLfb.address())
            self.nativeBoundary(app, cpu, "THRASH_sync outside the CPU completion contract");
        // Modern sync(0) invokes grFinish and returns 0. CPU writes have
        // already completed on this VM owner before the draw returns.
        static thread_local unsigned observations = 0;
        if (observations++ < 4) std::puts("[cpu-thrash-native-sync] arg=0 completed=1 eax=0");
        cpu.eax = 0;
        cpu.esp += 8;
    }
#endif

    static constexpr Export surfaceBindings[] = {
        {0x9ef958, "_THRASH_setvideomode@12 (CPU Loading probe)", &videoMode},
        {0x9ef938, "_THRASH_window@4 (CPU Loading probe)", &selectWindow},
        {0x9ef970, "_THRASH_clearwindow@0 (CPU Loading probe)", &clearWindow},
        {0x9ef940, "_THRASH_pageflip@0 (CPU Loading probe)", &flipWindow},
        {0x9ef950, "_THRASH_flushwindow@0 (CPU Loading probe)", &flushWindow},
        {0x9ef92c, "_THRASH_clip@16 (CPU Loading probe)", &clipWindow},
        {0x9ef94c, "_THRASH_drawquad@16 (CPU Loading probe)", &loadingDraw<4>},
        {0x9ef974, "_THRASH_drawtri@12 (CPU Loading probe)", &loadingDraw<3>},
    };
    static constexpr uint32_t modeTableOffset = 0x200;
    uint32_t modeTable() const { return base() + modeTableOffset; }
    uint32_t surfaceEntry(size_t index) const { return base() + 0x180 + 4 * index; }

    void testAddressing(x86::CPU& cpu)
    {
        const auto binding = getMemory<uint32_t>(0x9ef96c);
        const std::array clamp{AddressMode::clampToEdge, AddressMode::clampToEdge};
        const std::array repeat{AddressMode::repeat, AddressMode::repeat};
        expect(cpu, !addressing && invoke(cpu, binding, {13, 0}) == 1 && addressing == clamp,
               "THRASH_setstate clamp S/T or return ABI");
        expect(cpu, invoke(cpu, binding, {13, 1}) == 1 && addressing == repeat,
               "THRASH_setstate repeat S/T or return ABI");
        expect(cpu, !setAddressing(12, 0) && !setAddressing(13, 2) && addressing == repeat,
               "unsupported THRASH_setstate changed addressing");
        expect(cpu, !fogMode && !setFog(14, 1) && !setFog(21, 0) && !fogMode,
               "unsupported THRASH_setstate changed fog");
        expect(cpu, invoke(cpu, binding, {14, 0}) == 1 && fogMode == 0 && addressing == repeat,
               "THRASH_setstate fog-off state or return ABI");
        fogMode.reset();
        addressing.reset();
        std::puts("CPU-THRASH-ADDRESSING-PASS: stdcall, both axes clamp then repeat, unsupported requests leave state unchanged");
        std::puts("CPU-THRASH-FOG-OFF-PASS: stdcall, mode 0 published, unsupported states rejected");
    }

    void testTextureSelection(x86::CPU& cpu)
    {
        const auto handle = invoke(cpu, entry(1), {tileEdge,tileEdge,3,0,0});
        const auto state = getMemory<uint32_t>(0x9ef96c);
        expect(cpu, handle && !invoke(cpu, state, {1,handle}) && !selected, "selection accepted an unuploaded texture");
        {
            win32::MemMap payload(tilePitch * tileEdge);
            const auto address = payload.getBlockStart();
            std::memset(&getMemory<uint8_t>(address), 0xff, tilePitch * tileEdge);
            expect(cpu, invoke(cpu, entry(2), {handle,address,0}) == handle, "selection fixture upload");
        }
        expect(cpu, invoke(cpu, state, {1,handle}) == 1 && selected == handle && loadingTile(selected) &&
                    !invoke(cpu, state, {1,handle+4}) && selected == handle &&
                    invoke(cpu, entry(4), {0}) == 1 && !selected &&
                    invoke(cpu, entry(4), {handle}) == 1 && selected == handle,
               "selection and detachment ABI or ownership");
        expect(cpu, invoke(cpu, entry(3), {}) == 1 && !selected && !loadingTile(handle) &&
                    !invoke(cpu, state, {1,handle}) && !selected, "selection outlived reset");
        std::puts("CPU-LOADING-SELECTION-PASS: uploaded source, invalid and retired handles, state and direct ABI, detach and reset");
    }
#endif

    static constexpr Export bindings[] = {
        {0x9ef980, "_THRASH_about@0 (CPU probe)", &about},
        {0x9ef968, "_THRASH_talloc@20 (CPU probe)", &allocate},
        {0x9ef964, "_THRASH_tupdate@12 (CPU probe)", &update},
        {0x9ef918, "_THRASH_treset@0 (CPU probe)", &reset},
        {0x9ef934, "_THRASH_settexture@4 (unavailable in CPU probe)", &drawing},
#ifdef SERVER_1B_FRD_SFX
        {0x9ef96c, "_THRASH_setstate@8 (audited CPU states)", &setState},
#endif
    };

    uint32_t invoke(x86::CPU& cpu, uint32_t pc, std::initializer_list<uint32_t> args)
    {
        const auto saved = cpu;
        const uint32_t stack = 4 + 4 * args.size();
        cpu.esp -= stack;
        expect(cpu, win32::MemMap::containsRange(cpu.esp, stack), "CPU THRASH caller stack");
        getMemory<uint32_t>(cpu.esp) = 0x600000;
        unsigned index = 1;
        for (auto value : args) getMemory<uint32_t>(cpu.esp + 4 * index++) = value;
        dynamic_call(pc, cpu);
        expect(cpu, !cpu.terminate && cpu.esp == saved.esp && cpu.efs == saved.efs, "CPU THRASH stdcall/FS");
        const auto result = cpu.eax;
        cpu = saved;
        return result;
    }

public:
    CpuTextureApp() : nfs3hp::Application("nfs3.exe")
    {
        if (!provider) std::abort();
        for (size_t i = 0; i < std::size(bindings); ++i)
            registerMethod(entry(i), {bindings[i].name, bindings[i].invoke});
    }

#ifdef SERVER_1B_LIVE_IPX
    void registerNativeModule(win32::Library& module,
                              void (*boundary)(win32::WinApplication*, x86::CPU&, const char*))
    {
        struct Name { uint32_t slot; const char* symbol; };
        static constexpr Name names[] = {
#include "native_thrash_exports.h"
        };
        nativeModule = true;
        nativeBoundary = boundary;
        prepareTextureDescriptor();
        for (const auto& name : names) {
            win32::MethodPtr target = unsupportedNativeExport;
            for (const auto& binding : bindings) {
                if (binding.slot == name.slot && binding.invoke != &drawing) target = binding.invoke;
            }
            switch (name.slot) {
                case 0x9ef978: target = nativeInit; break;
                case 0x9ef97c: target = nativeRestore; break;
                case 0x9ef944: target = nativeSelectDisplay; break;
                case 0x9ef958: target = nativeVideoMode; break;
                case 0x9ef938: target = selectWindow; break;
                case 0x9ef92c: target = clipWindow; break;
                case 0x9ef94c: target = loadingDraw<4>; break;
                case 0x9ef90c: target = nativeDrawLineMesh; break;
                case 0x9ef928: target = nativeDrawLine; break;
                case 0x9ef930: target = nativeDrawQuadMesh; break;
                case 0x9ef970: target = clearWindow; break;
                case 0x9ef940: target = flipWindow; break;
                case 0x9ef950: target = flushWindow; break;
                case 0x9ef948: target = nativeSync; break;
                case 0x9ef954: target = nativeLockWindow; break;
                case 0x9ef95c: target = nativeUnlockWindow; break;
                case 0x9ef93c: target = flushWindow; break; // Modern RVA 28d0 is also a bare RET.
                default: break;
            }
            module.registerSymbol(name.symbol, target);
            if (target == unsupportedNativeExport || target == nativeDrawLine ||
                target == nativeDrawQuadMesh || target == nativeDrawLineMesh)
                nativeUnsupportedExports.emplace(module[name.symbol].first, name.symbol);
        }
        module.registerSymbols(this);
    }

    void verifyNativeLfb(x86::CPU& cpu, uint32_t mode)
    {
        const auto window = uint32_t(getMemory<uint32_t>(0x9ef938));
        const auto lock = uint32_t(getMemory<uint32_t>(0x9ef954));
        const auto unlock = uint32_t(getMemory<uint32_t>(0x9ef95c));
        expect(cpu, window && lock && unlock && !nativeLfb.address(), "CPU THRASH LFB test starts unlocked");
        using Rgba = std::array<uint8_t, 4>;
        const Rgba front{128,64,32,64}, nextRow{0,255,0,7}, back{0,0,255,19};
        std::copy(front.begin(), front.end(), surface.rgbaRow(0,0));
        std::copy(nextRow.begin(), nextRow.end(), surface.rgbaRow(0,1));
        std::copy(back.begin(), back.end(), surface.rgbaRow(1,0));

        expect(cpu, invoke(cpu, window, {1}) == 1, "CPU THRASH LFB select front");
        const auto descriptor = invoke(cpu, lock, {});
        expect(cpu, descriptor && win32::MemMap::containsRange(descriptor, 24), "CPU THRASH LFB descriptor mapping");
        const NativeLfb::Descriptor fields = getMemory<NativeLfb::Descriptor>(descriptor);
        const uint32_t pixels = fields[0], pitch = 1280, bytes = pitch * 480;
        expect(cpu, fields == NativeLfb::Descriptor{pixels,pitch,4,640,480,0} &&
                    win32::MemMap::containsRange(pixels, bytes) &&
                    !win32::MemMap::containsRange(pixels, bytes + 1) &&
                    getMemory<uint16_t>(pixels) == 0x8204 && getMemory<uint16_t>(pixels + pitch) == 0x07e0,
               "CPU THRASH LFB RGB565, range and top-left row order");
        expect(cpu, !invoke(cpu, lock, {}) && !invoke(cpu, unlock, {descriptor + 4}) &&
                    !invoke(cpu, mode, {1,2,1}), "CPU THRASH LFB conflicts");
        getMemory<uint32_t>(descriptor + 0x14) = 1;
        expect(cpu, !invoke(cpu, unlock, {descriptor}) && nativeLfb.address() == descriptor,
               "CPU THRASH LFB rejects modified metadata");
        getMemory<uint32_t>(descriptor + 0x14) = 0;
        getMemory<uint16_t>(pixels + bytes - 2) = 0xf800;
        expect(cpu, surface.pixelAt(0,639,479) != Rgba{255,0,0,255} && invoke(cpu, window, {2}) == 1 &&
                    invoke(cpu, unlock, {descriptor}) == 1 && surface.pixelAt(0,639,479) == Rgba{255,0,0,255} &&
                    surface.pixelAt(0,0,0) == front && surface.pixelAt(0,0,1) == nextRow &&
                    surface.pixelAt(1,0,0) == back && !win32::MemMap::containsRange(pixels, 2) &&
                    !win32::MemMap::containsRange(descriptor, 24) && !invoke(cpu, unlock, {descriptor}),
               "CPU THRASH LFB publishes only dirty words to the acquired buffer and retires mappings");

        const auto backDescriptor = invoke(cpu, lock, {});
        expect(cpu, backDescriptor && win32::MemMap::containsRange(backDescriptor, 24) &&
                    getMemory<uint32_t>(backDescriptor + 0x14) == 1, "CPU THRASH LFB select back");
        const uint32_t backPixels = getMemory<uint32_t>(backDescriptor);
        expect(cpu, getMemory<uint16_t>(backPixels) == 0x001f && invoke(cpu, unlock, {backDescriptor}) == 1 &&
                    surface.pixelAt(1,0,0) == back, "CPU THRASH LFB unchanged back buffer");
        const auto abandonedDescriptor = invoke(cpu, lock, {});
        expect(cpu, abandonedDescriptor && win32::MemMap::containsRange(abandonedDescriptor, 24),
               "CPU THRASH LFB lock before close");
        const uint32_t abandonedPixels = getMemory<uint32_t>(abandonedDescriptor);
        expect(cpu, !invoke(cpu, mode, {0,0,0}) && !nativeLfb.address() &&
                    !win32::MemMap::containsRange(abandonedDescriptor, 24) &&
                    !win32::MemMap::containsRange(abandonedPixels, 2) && !invoke(cpu, lock, {}),
               "CPU THRASH LFB close retires an open descriptor");
        std::puts("[cpu-thrash-native-lfb-check] RGB565 pitch=1280 topLeft=8204 nextRow=07e0 back=001f"
                  " dirtyFront=1 untouchedAlpha=1 rejects=1 mappingsRetired=1 closeWithLock=1");
    }

    void verifyNativeClip(x86::CPU& cpu, uint32_t mode)
    {
        const auto window = uint32_t(getMemory<uint32_t>(0x9ef938));
        const auto clip = uint32_t(getMemory<uint32_t>(0x9ef92c));
        expect(cpu, window && clip && invoke(cpu, mode, {1,2,1}) == 1, "CPU THRASH clip test mode");
        std::puts("[cpu-thrash-native-clip-control-begin]");
        const auto rectangle = [](float l, float t, float r, float b) {
            return std::array<LoadingVertex,4>{{
                {l,t,0,1,0xffffffff,0,0,0}, {r,t,0,1,0xffffffff,0,1,0},
                {r,b,0,1,0xffffffff,0,1,1}, {l,b,0,1,0xffffffff,0,0,1}}};
        };
        const auto frame = rectangle(0,0,nativeWidth,nativeHeight);
        const auto spanning = rectangle(3,6,19,23);
        const auto configure = [&] {
            return surface.configureBlend(0) && surface.configureCull(1) && surface.configureDepth(0);
        };
        const std::array<uint8_t,2> red1555{0x00,0xfc}, green1555{0xe0,0x83};
        using Rgba = std::array<uint8_t,4>;
        const Rgba red{255,0,0,255}, green{0,255,0,255}, blank{};
        expect(cpu, configure() && invoke(cpu, window, {2}) == 1 &&
                    invoke(cpu, clip, {0,0,nativeWidth,nativeHeight}) == 1 &&
                    surface.drawLoadingTile(frame, red1555.data(), 1, 2) &&
                    surface.uniform(1, red) && surface.uniform(0, blank),
               "CPU THRASH full-frame clip and selected back buffer");

        expect(cpu, invoke(cpu, clip, {7,11,13,16}) == 1 &&
                    !surface.setClip(13,11,7,16) && !surface.setClip(7,11,13,11) &&
                    !surface.setClip(7,11,nativeWidth + 1,16) &&
                    invoke(cpu, window, {1}) == 1 &&
                    surface.drawLoadingTile(spanning, red1555.data(), 1, 2) &&
                    surface.uniform(1, red) && invoke(cpu, window, {2}) == 1 &&
                    surface.drawLoadingTile(spanning, green1555.data(), 1, 2),
               "CPU THRASH clip bounds, invalid rect and select with active clip");
        for (unsigned y = 0; y < nativeHeight; ++y) {
            for (unsigned x = 0; x < nativeWidth; ++x) {
                const bool inside = x >= 7 && x < 13 && y >= 11 && y < 16;
                expect(cpu, surface.pixelAt(0,x,y) == (inside ? red : blank) &&
                            surface.pixelAt(1,x,y) == (inside ? green : red),
                       "CPU THRASH half-open clip preserved pixels on both buffers");
            }
        }

        expect(cpu, invoke(cpu, mode, {0,0,0}) == 0 && !surface.live() &&
                    invoke(cpu, mode, {1,2,1}) == 1 && configure() &&
                    surface.drawLoadingTile(frame, red1555.data(), 1, 2) &&
                    surface.uniform(1, red) && surface.uniform(0, blank),
               "CPU THRASH reopen resets full-frame clip");
        std::puts("[cpu-thrash-native-clip-check] full=307200 smaller=30 perBuffer outside=307170 perBuffer"
                  " topLeft=1 rightBottomExclusive=1 selectPreserves=1 invalidRejected=1 reopenFull=1");
    }

    void verifyNativeAlpha(x86::CPU& cpu, uint32_t mode)
    {
        const auto state = uint32_t(getMemory<uint32_t>(0x9ef96c));
        const auto clip = uint32_t(getMemory<uint32_t>(0x9ef92c));
        expect(cpu, state && clip && invoke(cpu, mode, {1,2,1}) == 1 &&
                    invoke(cpu, state, {104,0}) == 1 && invoke(cpu, clip, {7,11,12,12}) == 1 &&
                    surface.getAlphaReference() == 0, "CPU THRASH alpha test starts with opening defaults");
        std::puts("[cpu-thrash-native-alpha-control-begin]");
        using Rgba = std::array<uint8_t,4>;
        const Rgba basePixel{20,40,60,17};
        auto* row = surface.rgbaRow(1,11);
        for (unsigned x = 6; x <= 12; ++x)
            std::copy(basePixel.begin(), basePixel.end(), row + 4 * x);
        expect(cpu, invoke(cpu, state, {10,2}) == 1 && surface.getAlphaReference() == 0 &&
                    surface.compositePixel(7,11,{255,0,0,0}) && surface.pixelAt(1,7,11) == basePixel &&
                    surface.compositePixel(7,11,{255,0,0,1}) && surface.pixelAt(1,7,11) == Rgba{21,40,60,1},
               "CPU THRASH alpha default zero, equality rejected and one accepted");
        // The native path keeps reference zero. Use a nonzero reference only
        // in this control so it can distinguish all three comparator cases.
        surface.setAlphaReference(127);
        expect(cpu, !surface.configureNativeAlphaTest(1) && invoke(cpu, state, {10,2}) == 1 &&
                    surface.getAlphaReference() == 127 &&
                    surface.compositePixel(8,11,{220,140,20,126}) && surface.pixelAt(1,8,11) == basePixel &&
                    surface.compositePixel(9,11,{220,140,20,127}) && surface.pixelAt(1,9,11) == basePixel &&
                    surface.compositePixel(10,11,{220,140,20,128}) &&
                    surface.pixelAt(1,10,11) == Rgba{120,90,40,128} &&
                    !surface.compositePixel(6,11,{220,140,20,128}) && surface.pixelAt(1,6,11) == basePixel &&
                    !surface.compositePixel(12,11,{220,140,20,128}) && surface.pixelAt(1,12,11) == basePixel,
               "CPU THRASH GREATER discards below/equal before blend and preserves clip");

        expect(cpu, invoke(cpu, state, {2,0}) == 1 && invoke(cpu, state, {4,0}) == 1 &&
                    surface.cullMode() == 0, "CPU THRASH cull-off and depth-off state");
        const std::array<LoadingVertex,4> quad{{
            {11,11,0,1,0xffffffff,0,0,0},{13,11,0,1,0xffffffff,0,1,0},
            {13,12,0,1,0xffffffff,0,1,1},{11,12,0,1,0xffffffff,0,0,1}}};
        const std::array<uint8_t,2> opaqueBlack1555{0,0x80};
        expect(cpu, surface.drawLoadingTile(quad, opaqueBlack1555.data(), 1, 2) &&
                    surface.pixelAt(1,11,11) == Rgba{0,0,0,255} && surface.pixelAt(1,12,11) == basePixel &&
                    surface.pixelAt(0,11,11) == Rgba{}, "CPU THRASH chromakey disabled in clipped Loading quad");
        auto solid = quad;
        for (auto& v : solid) v.color = 0xff162137;
        expect(cpu, surface.drawNativeColorRect(solid) && surface.pixelAt(1,11,11) == Rgba{22,33,55,255} &&
                    surface.pixelAt(1,12,11) == basePixel && surface.pixelAt(0,11,11) == Rgba{},
               "CPU THRASH constant untextured color, clip and target");
        auto gradient = solid;
        gradient[0].color = gradient[3].color = 0xff4060a0;
        gradient[1].color = gradient[2].color = 0xff080c14;
        expect(cpu, surface.drawNativeColorRect(gradient) && surface.pixelAt(1,11,11) == Rgba{50,75,125,255} &&
                    surface.pixelAt(1,12,11) == basePixel && surface.pixelAt(0,11,11) == Rgba{},
               "CPU THRASH opaque horizontal ramp uses pixel centers and preserves clip");
        gradient[2].x += 1;
        expect(cpu, !surface.drawNativeColorRect(gradient) && surface.pixelAt(1,11,11) == Rgba{50,75,125,255},
               "CPU THRASH rejects a nonrectangular quad");
        const std::array<LoadingVertex,4> panel{{
            {10,10,0,1,0x0c000060,0,0,1},{14,10,0,1,0x01000050,0,0,0},
            {14,14,0,1,0x10000020,0,1,0},{10,14,0,1,0x10000010,0,1,1}}};
        expect(cpu, invoke(cpu, clip, {11,11,13,13}) == 1, "CPU THRASH clip for Start panel");
        for (unsigned y = 11; y <= 12; ++y) {
            auto* row = surface.rgbaRow(1,y);
            for (unsigned x = 10; x <= 12; ++x)
                std::copy(basePixel.begin(), basePixel.end(), row + x * 4);
        }
        surface.setAlphaReference(13);
        expect(cpu, surface.drawNativeColorRect(panel) && surface.pixelAt(1,11,11) == Rgba{19,38,61,14} &&
                    surface.pixelAt(1,12,11) == basePixel && surface.pixelAt(1,11,12) == Rgba{19,38,60,15} &&
                    surface.pixelAt(1,10,11) == basePixel && surface.pixelAt(0,11,11) == Rgba{},
               "CPU THRASH Start panel interpolates both triangles before alpha test and blend");
        std::puts("[cpu-thrash-native-color-check] solid=22,33,55,255 horizontalRamp=50,75,125,255"
                  " alphaPanel=19,38,61,14;19,38,60,15 clip=preserved");
        expect(cpu, invoke(cpu, mode, {0,0,0}) == 0 && invoke(cpu, mode, {1,2,1}) == 1 &&
                    surface.getAlphaReference() == 0 && invoke(cpu, state, {104,0}) == 1 &&
                    surface.compositePixel(0,0,{255,0,0,1}) && surface.compositePixel(0,0,{255,0,0,0}) &&
                    surface.pixelAt(1,0,0) == Rgba{1,0,0,0}, "CPU THRASH opening resets reference and comparison");
        std::puts("[cpu-thrash-native-alpha-check] ref=0 alpha0=discard alpha1=blend ref=127"
                  " alpha126=discard alpha127=discard alpha128=blend RGBA=120,90,40,128"
                  " clip=preserved black1555=drawn cullOff=1 reopenDefaults=1");
    }

    void verifyAndRetireNativeDisplay(x86::CPU& cpu)
    {
        if (!nativeDeviceSelected) return;
        const auto init = uint32_t(getMemory<uint32_t>(0x9ef978));
        const auto mode = uint32_t(getMemory<uint32_t>(0x9ef958));
        const auto select = uint32_t(getMemory<uint32_t>(0x9ef944));
        const auto restore = uint32_t(getMemory<uint32_t>(0x9ef97c));
        const auto wasOpen = surface.live();
        if (!textures.empty()) {
            const auto resetTextures = uint32_t(getMemory<uint32_t>(0x9ef918));
            const auto liveHandle = textures.begin()->first;
            expect(cpu, resetTextures && invoke(cpu, resetTextures, {}) == 1 && !selected &&
                        !win32::MemMap::containsRange(liveHandle, sizeof(Descriptor)) &&
                        !selectNativeTexture(liveHandle),
                   "CPU THRASH abort cleanup releases textures and rejects retired selection");
        }
        expect(cpu, init && mode && select && restore && textures.empty() && !arena.allocations(),
               "CPU THRASH native lifecycle exports or ownership");
        expect(cpu, !invoke(cpu, select, {1}) && !invoke(cpu, mode, {2,2,1}) &&
                    !invoke(cpu, mode, {1,2,0}) && surface.live() == wasOpen,
               "unsupported CPU THRASH device/mode changed startup state");
        const ModeTable publishedModes = getMemory<ModeTable>(modeTable());
        expect(cpu, publishedModes == nativeModes &&
                    getMemory<uint32_t>(base() + 0x3c) == 1 &&
                    getMemory<uint32_t>(base() + 0x40) == modeTable(), "CPU THRASH native mode catalogue");
        if (wasOpen)
            expect(cpu, surface.widthPixels() == nativeWidth && surface.heightPixels() == nativeHeight &&
                        surface.pitchBytes() == nativeWidth * 4 && surface.colorBytes() == nativeWidth * nativeHeight * 4 &&
                        surface.depthBytes() == nativeWidth * nativeHeight * 2,
                   "CPU THRASH native surface layout");
        // Pixel probes require a complete image. The display still retires
        // below when the dedicated world omitted its presentation.
        if (wasOpen && !nativeWorldPixelsOmitted && !nativeLfb.address()) {
            verifyNativeLfb(cpu, mode);
            verifyNativeClip(cpu, mode);
            verifyNativeAlpha(cpu, mode);
        }
        expect(cpu, invoke(cpu, mode, {0,0,0}) == 0 && !surface.live() &&
                    invoke(cpu, restore, {}) == 1 && !nativeDeviceSelected && !preparedMode.live() &&
                    !surface.colorBytes() && !surface.depthBytes() && !getMemory<uint32_t>(base() + 0x3c) &&
                    !getMemory<uint32_t>(base() + 0x40) && !invoke(cpu, select, {0}) &&
                    !invoke(cpu, mode, {1,2,1}), "CPU THRASH native display teardown");
        expect(cpu, invoke(cpu, init, {}) == 1 && preparedMode.live() && !surface.live() &&
                    !invoke(cpu, init, {}) && preparedMode.live() &&
                    invoke(cpu, restore, {}) == 1 && !preparedMode.live() && !preparedMode.colorBytes() &&
                    !preparedMode.depthBytes() && !getMemory<uint32_t>(base() + 0x3c) &&
                    !getMemory<uint32_t>(base() + 0x40), "CPU THRASH restore before mode opening");
        std::printf("[cpu-thrash-native-display-check] wasOpen=%u deviceAndModeReject=1 closed=1"
                    " rowCounts=3,2 catalogRetired=1 duplicateInitRejected=1 unopenedInitRetired=1 bytes=0\n",
                    unsigned(wasOpen));
    }
#endif

#ifdef SERVER_1B_FRD_SFX
    void startLoadingSurface(x86::CPU& cpu,
                             void (*boundary)(win32::WinApplication*, x86::CPU&, const char*))
    {
        windowBoundary = boundary;
        expect(cpu, loading && textures.empty() && !arena.allocations() && !surface.live(),
               "CPU Loading surface requires an unused texture provider");
        for (size_t i = 0; i < std::size(surfaceBindings); ++i) {
            const auto& binding = surfaceBindings[i];
            expect(cpu, !getMemory<uint32_t>(binding.slot), "Loading surface export already bound");
            registerMethod(surfaceEntry(i), {binding.name, binding.invoke});
            getMemory<uint32_t>(binding.slot) = surfaceEntry(i);
        }
        // Test open/close under the same stdcall/FS checks as the texture provider.
        loading = false;
        expect(cpu, !invoke(cpu, surfaceEntry(0), {2,2,1}) && !surface.live() &&
                    !invoke(cpu, surfaceEntry(0), {1,2,0}) && !surface.live(), "unsupported Loading mode opened");
        expect(cpu, invoke(cpu, surfaceEntry(0), {1,2,1}) == 1 &&
                    surface.widthPixels() == LoadingSurface::width && surface.heightPixels() == LoadingSurface::height &&
                    surface.pitchBytes() == 7680 && surface.colorBytes() == 8294400 && surface.depthBytes() == 4147200,
               "backed Loading mode failed to open with the expected CPU layout");
        expect(cpu, invoke(cpu, surfaceEntry(1), {2}) == 1 &&
                    invoke(cpu, getMemory<uint32_t>(0x9ef96c), {3,0x00123456}) == 1,
               "CPU Loading target/color state");
        expect(cpu, invoke(cpu, surfaceEntry(5), {0,0,1920,1080}) == 1, "CPU FullHD clip");
        invoke(cpu, surfaceEntry(2), {});
        expect(cpu, surface.uniform(1,{0x12,0x34,0x56,0}) && surface.uniform(0,{0,0,0,0}) &&
                    surface.depthCleared(), "CPU Loading clear exceeded its target or ignored pitch/depth");
        invoke(cpu, surfaceEntry(4), {});
        invoke(cpu, surfaceEntry(3), {});
        expect(cpu, surface.uniform(0,{0x12,0x34,0x56,0}) && surface.uniform(1,{0,0,0,0}) &&
                    surface.presents == 1, "CPU Loading pageflip did not publish the back image");
        using Rgba = std::array<uint8_t,4>;
        const auto setStateEntry = getMemory<uint32_t>(0x9ef96c);
        expect(cpu, !surface.compositePixel(10,10,{220,140,20,128}) &&
                    invoke(cpu, surfaceEntry(5), {10,10,12,12}) == 1 &&
                    invoke(cpu, setStateEntry, {3,0x0014283c}) == 1 &&
                    invoke(cpu, setStateEntry, {104,0}) == 1 && invoke(cpu, setStateEntry, {2,1}) == 1 &&
                    !surface.configureBlend(2) && !surface.configureCull(2) && surface.cullMode() == 1,
               "CPU Loading blend/cull state or ABI");
        const auto blend = surface.blendFactors();
        expect(cpu, !invoke(cpu, setStateEntry, {706,1}) && surface.blendFactors() == blend && surface.cullMode() == 1,
               "Modern's unsupported selector changed blend or cull state");
        invoke(cpu, surfaceEntry(2), {});
        expect(cpu, surface.compositePixel(10,10,{220,140,20,128}) && surface.pixelAt(1,10,10) == Rgba{120,90,40,128} &&
                    surface.compositePixel(10,10,{255,255,255,0}) && surface.pixelAt(1,10,10) == Rgba{120,90,40,0} &&
                    surface.compositePixel(11,10,{9,8,7,255}) && surface.pixelAt(1,11,10) == Rgba{9,8,7,255} &&
                    !surface.compositePixel(12,10,{9,8,7,255}) && surface.pixelAt(1,12,10) == Rgba{0,0,0,0} &&
                    surface.pixelAt(0,10,10) == Rgba{0x12,0x34,0x56,0}, "CPU Loading RGBA blend, clip or target mismatch");
        std::puts("CPU-LOADING-BLEND-PASS: partial/transparent/opaque RGBA, clip and target, stdcall and rejected values");
        invoke(cpu, surfaceEntry(2), {});
        expect(cpu, invoke(cpu, setStateEntry, {104,1}) == 1 &&
                    surface.blendFactors() == std::array<uint32_t,4>{1,4,4,0} &&
                    surface.compositePixel(10,10,{220,140,20,128}) &&
                    surface.pixelAt(1,10,10) == Rgba{130,110,70,128} &&
                    surface.compositePixel(10,10,{240,250,255,255}) &&
                    surface.pixelAt(1,10,10) == Rgba{255,255,255,255} &&
                    invoke(cpu, setStateEntry, {104,0}) == 1 && surface.blendFactors() == blend,
               "CPU additive alpha blend saturation or state transition");
        std::puts("CPU-ADDITIVE-ALPHA-PASS: Modern (104,1), RGBA and saturation");
        testTextureSelection(cpu);
        expect(cpu, !invoke(cpu, surfaceEntry(0), {0,0,0}) && !surface.live() &&
                    !surface.colorBytes() && !surface.depthBytes() && !surface.blendFactors() && !surface.cullMode(),
               "CPU Loading close did not release the images and state");
        // A real CPU surface stands in for the already-open menu at the start of
        // the visible trace. It is not part of the experimental mode catalog.
        expect(cpu, surface.open(640,480), "CPU menu surface allocation");
        clearColor = 0;
        loading = true;

        using Table = std::array<std::array<uint32_t,10>,2>;
        expect(cpu, win32::MemMap::containsRange(modeTable(), sizeof(Table)), "unmapped THRASH Loading mode table");
        getMemory<Table>(modeTable()) = Table{{{}, LoadingSurface::mode}};
        getMemory<uint32_t>(base() + 0x3c) = 1;
        getMemory<uint32_t>(base() + 0x40) = modeTable();
        std::printf("[cpu-loading-catalog] rows=1 table=0x%x row1=1920x1080 logicalBpp=16 driverCode=0x%x"
                    " rgbaPitch=7680 frontBytes=8294400 backBytes=8294400 logicalDepthBytes=4147200 menu=640x480\n",
                    modeTable(), unsigned(driver_glide3::Packed1080));
    }

    void retireLoadingSurface(x86::CPU& cpu)
    {
        surface.close();
        checkTextureRelease(cpu);
        std::printf("[cpu-loading-release] surfaces=%u bytes=%u depthBytes=%u\n",
                    unsigned(surface.live()), surface.colorBytes(), surface.depthBytes());
    }
#endif

private:
    void prepareTextureDescriptor()
    {
        // Publish only resource fields read by the verified EA conversion.
        // The descriptor has no video modes or presentation capabilities.
        std::memset(&getMemory<uint8_t>(base()), 0, 0x100);
        getMemory<uint32_t>(base() + 0x08) = 0x68;
        for (auto offset : {0x10, 0x1c}) getMemory<uint32_t>(base() + offset) = minEdge;
        for (auto offset : {0x14, 0x20}) getMemory<uint32_t>(base() + offset) = maxEdge;
        getMemory<uint32_t>(base() + 0x30) = base() + 0x68;
        for (const auto format : {3u, 7u})
            getMemory<uint32_t>(base() + 0x68 + 4 * format) = toGlide(format) != 0;
    }

public:
    void startTextureLoading(x86::CPU& cpu)
    {
        expect(cpu, getMemory<uint32_t>(aboutSlot) == 0, "THRASH_about already published");
        for (const auto& binding : bindings)
            expect(cpu, getMemory<uint32_t>(binding.slot) == 0, "THRASH export already bound");
        prepareTextureDescriptor();
        for (size_t i = 0; i < std::size(bindings); ++i)
            getMemory<uint32_t>(bindings[i].slot) = entry(i);
        invoke(cpu, 0x4f853c, {}); // Original EA refresh calls _THRASH_about and publishes EAX.
        expect(cpu, getMemory<uint32_t>(aboutSlot) == base(), "EA did not publish CPU THRASH_about");
        std::printf("[cpu-thrash-about] pointer=0x%x layout=0x68 min=1/1 max=512/512 formats=0x%x fmt3=1"
                    " fmt7=%d capacity=%u drawing=0\n", base(), base() + 0x68, argb4444, arena.budget());

        testDescriptor(cpu);
        if (argb4444) testArgb4444(cpu);
#ifdef SERVER_1B_FRD_SFX
        testAddressing(cpu);
#endif
        loading = true;
    }

    void testDescriptor(x86::CPU& cpu)
    {
        expect(cpu, !invoke(cpu, entry(1), {64,64,2,0,0}) &&
                    !invoke(cpu, entry(1), {1024,1024,3,0,0}) && textures.empty() && !arena.allocations(),
               "unsupported CPU THRASH allocation changed state");
        const auto first = invoke(cpu, entry(1), {64,64,3,0,0});
        const auto second = invoke(cpu, entry(1), {64,64,3,0,0});
        expect(cpu, first && second && first != second && win32::MemMap::containsRange(first, 32),
               "CPU THRASH descriptor identity");
        const Descriptor desc = getMemory<Descriptor>(first), next = getMemory<Descriptor>(second);
        expect(cpu, desc.small == 6 && desc.large == 6 && !desc.aspect && desc.format == 11 &&
                    !desc.data && !desc.start && desc.mask == 3 && !desc.next &&
                    next.start == 8192 && next.next == first, "CPU THRASH descriptor layout");
        win32::MemMap source(8192);
        const auto address = source.getBlockStart();
        auto* data = &getMemory<uint8_t>(address);
        for (size_t i = 0; i < 8192; ++i) data[i] = uint8_t(i ^ (i >> 8));
        const auto expected = digest(data, 8192);
        expect(cpu, invoke(cpu, entry(2), {first,address,0}) == first,
               "CPU THRASH upload identity");
        expect(cpu, !invoke(cpu, entry(2), {first,address+1,0}) &&
                    !invoke(cpu, entry(2), {first,address,1}),
               "CPU THRASH accepted invalid data or palette");
        std::memset(data, 0, 8192);
        const auto& texture = textures.at(first);
        expect(cpu, texture.uploaded && texture.descriptor.data == address &&
                    digest(texture.pixels.data(), texture.pixels.size()) == expected,
               "CPU THRASH upload does not own the bytes");
        expect(cpu, invoke(cpu, entry(3), {}) == 1 && textures.empty() && !arena.allocations() &&
                    !win32::MemMap::containsRange(first, 32) && !win32::MemMap::containsRange(second, 32) &&
                    !invoke(cpu, entry(2), {first,address,0}), "CPU THRASH descriptor lifetime");
        std::puts("CPU-THRASH-LIFECYCLE-PASS: ABI, distinct descriptors, owned upload, invalid calls and reset");
    }

    void testArgb4444(x86::CPU& cpu)
    {
        const auto handle = invoke(cpu, entry(1), {2,2,7,0,0});
        expect(cpu, handle && win32::MemMap::containsRange(handle, 32) && cursor == 16,
               "ARGB4444 descriptor or aligned reservation");
        const Descriptor descriptor = getMemory<Descriptor>(handle);
        expect(cpu, descriptor.small == 1 && descriptor.large == 1 && !descriptor.aspect &&
                    descriptor.format == 12 && !descriptor.start && descriptor.mask == 3,
               "ARGB4444 guest descriptor layout");
        const std::array<uint16_t, 4> words{0x0123, 0x8a4f, 0x53c1, 0xf197};
        uint32_t source = 0;
        {
            win32::MemMap buffer(sizeof(words));
            source = buffer.getBlockStart();
            std::memcpy(&getMemory<uint8_t>(source), words.data(), sizeof(words));
            expect(cpu, invoke(cpu, entry(2), {handle,source,0}) == handle, "ARGB4444 upload ABI");
            std::memset(&getMemory<uint8_t>(source), 0, sizeof(words));
        }
        const auto& pixels = textures.at(handle).pixels;
        expect(cpu, pixels.size() == 2 * 4 && !win32::MemMap::containsRange(source, sizeof(words)),
               "ARGB4444 row pitch or source lifetime");
        for (size_t i = 0; i < words.size(); ++i) {
            const auto actual = uint32_t(pixels[2*i]) | (uint32_t(pixels[2*i+1]) << 8);
            for (const auto shift : {0, 4, 8, 12})
                expect(cpu, ((actual >> shift) & 15) == ((words[i] >> shift) & 15),
                       "ARGB4444 stored channel differs from source");
        }
        expect(cpu, invoke(cpu, entry(3), {}) == 1 && !win32::MemMap::containsRange(handle, 32) &&
                    textures.empty() && !arena.allocations(), "ARGB4444 reset ownership");
        std::puts("CPU-ARGB4444-PASS: pitch=4 bytes=8, A/R/G/B exact after source release, reset retired descriptor");
    }

    size_t textureCount() const { return textures.size(); }

    bool ownsTextureDescriptor(uint32_t handle) const
    {
        return textures.find(handle) != textures.end();
    }

    bool ownsGlyphTextureDescriptor(uint32_t handle)
    {
        return glyphTexture(handle) != nullptr;
    }

    void checkTextures(x86::CPU& cpu, uint32_t table, unsigned entries, size_t existing = 0)
    {
        expect(cpu, textures.size() == existing + entries && uploads == existing + entries &&
                    arena.allocations() == existing + entries &&
                    win32::MemMap::containsRange(table, entries * 44), "EA texture table count or upload coverage");
        std::set<uint32_t> descriptors;
        for (unsigned i = 0; i < entries; ++i) {
            const auto pointer = uint32_t(getMemory<uint32_t>(table + 44 * i + 4));
            const auto it = textures.find(pointer);
            expect(cpu, it != textures.end() && it->second.uploaded && descriptors.insert(pointer).second,
                   "EA texture handle does not uniquely own uploaded data");
            if (!i) {
                const auto& pixels = it->second.pixels;
                EM_ASM({ Module['frdFirstTexture']($0, $1); }, pixels.data(), pixels.size());
            }
        }
        std::printf("[cpu-thrash-loading] descriptors=%zu updates=%u textureBytes=%u\n", textures.size(), uploads, cursor);
    }

    uint32_t checkAlternate(x86::CPU& cpu, uint32_t descriptor, uint32_t index)
    {
        expect(cpu, descriptor && win32::MemMap::containsRange(descriptor, 44), "unmapped SFX descriptor during FRD");
        const auto handle = uint32_t(getMemory<uint32_t>(descriptor + 4));
        const auto it = textures.find(handle);
        expect(cpu, it != textures.end() && it->second.uploaded && it->second.descriptor.format == 12 &&
                    win32::MemMap::containsRange(handle, 32) &&
                    !std::memcmp(&getMemory<uint8_t>(handle), &it->second.descriptor, sizeof(Descriptor)),
               "SFX descriptor is not a live ARGB4444 resource");
        if (index == 0 || index == 5) {
            const auto& pixels = it->second.pixels;
            if (!frdprobe::liveNativeRace)
                EM_ASM({ Module['frdSfxPixels']($0, $1, $2); }, index, pixels.data(), pixels.size());
            else
                std::printf("[native-loading-sfx-pixels] index=%u bytes=%zu fnv1a=%08x\n",
                            index, pixels.size(), digest(pixels.data(), pixels.size()));
        }
        return handle;
    }

    void checkTextureRelease(x86::CPU& cpu)
    {
        expect(cpu, textures.empty() && !arena.allocations(), "CPU THRASH did not release track resources");
    }

    void finishTextureLoading(x86::CPU& cpu)
    {
        expect(cpu, invoke(cpu, entry(3), {}) == 1, "CPU THRASH reset return");
        checkTextureRelease(cpu);
    }
};
} // namespace frdprobe
