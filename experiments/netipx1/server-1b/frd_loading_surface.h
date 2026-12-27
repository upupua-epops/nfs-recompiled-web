#pragma once

#include "../../modern-glide3/open_contract.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <new>
#include <optional>
#include <utility>

namespace frdprobe {
struct LoadingVertex {
    float x, y, z, q;
    uint32_t color, secondary;
    float s, t;
};
static_assert(sizeof(LoadingVertex) == 32);

class LoadingSurface {
    using Image = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
    std::array<Image, 2> images{Image(nullptr, SDL_DestroySurface), Image(nullptr, SDL_DestroySurface)};
    std::unique_ptr<uint16_t[]> depth;
    driver_glide3::SurfaceLayout layout{};
    unsigned target = 1;
    SDL_Rect clip{};
    std::array<uint32_t,3> depthState{1, 3, 1}; // Logical CPU state for the tested menu surface.
    using Rgba = std::array<uint8_t,4>;
    static constexpr std::array<uint32_t,4> sourceAlphaBlend{1, 5, 4, 0};
    static constexpr std::array<uint32_t,4> additiveAlphaBlend{1, 4, 4, 0};
    std::optional<std::array<uint32_t,4>> blend;
    std::optional<uint32_t> cull;
#ifdef SERVER_1B_LIVE_IPX
    bool alphaGreater = false;
    uint8_t alphaReference = 0;
#endif

public:
    static constexpr uint32_t width = 1920, height = 1080;
    // Modern inserts a sentinel at index zero. The packed Glide resolution is
    // separate from these EA-facing fields (RVA 13a2..13d7).
    static constexpr std::array<uint32_t,10> mode = {width,height,16,4,1,3,2,0,0,0};

    bool open(uint32_t w, uint32_t h)
    {
        driver_glide3::SurfaceLayout next{};
        if (!driver_glide3::SurfaceLayout::checked(w,h,next)) return false;
        const auto pixels = size_t(w) * h;
        auto storage = std::unique_ptr<uint16_t[]>(new (std::nothrow) uint16_t[pixels]{});
        if (!storage) return false;
        auto pending = std::array<Image, 2>{Image(nullptr, SDL_DestroySurface), Image(nullptr, SDL_DestroySurface)};
        for (auto& image : pending) {
            image.reset(SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32));
            if (!image || !image->pixels || SDL_MUSTLOCK(image.get()) || image->w != int(w) ||
                image->h != int(h) || image->format != SDL_PIXELFORMAT_RGBA32 ||
                image->pitch != int(next.rgbaBytes / h) ||
                !SDL_FillSurfaceRect(image.get(), nullptr, SDL_MapSurfaceRGBA(image.get(),0,0,0,0)))
                return false;
        }
        images = std::move(pending);
        depth = std::move(storage);
        layout = next;
        clip = {0, 0, int(w), int(h)};
        target = 1;
        depthState = {1, 3, 1};
        blend.reset();
        cull.reset();
#ifdef SERVER_1B_LIVE_IPX
        alphaGreater = false;
        alphaReference = 0;
#endif
        presents = 0;
        clears = 0;
        return true;
    }

    bool live() const { return bool(images[0]); }
    uint32_t widthPixels() const { return layout.width; }
    uint32_t heightPixels() const { return layout.height; }
    uint32_t pitchBytes() const { return live() ? images[0]->pitch : 0; }
    uint32_t colorBytes() const { return layout.rgbaBytes; }
    uint32_t depthBytes() const { return layout.packedBytes; }
    uint32_t presents = 0, clears = 0;

    bool select(uint32_t window)
    {
        if (!live() || window > 2) return false;
        target = window == 2 ? 1 : 0;
        return true;
    }

    bool configureDepth(uint32_t value)
    {
        if (!live() || value > 1) return false;
        // Modern 0x308a preserves the mode, selects ALWAYS and masks writes.
        // Modern 0x30a9 selects Z, LEQUAL and enables writes.
        if (value) depthState = {1, 3, 1};
        else {
            depthState[1] = 7;
            depthState[2] = 0;
        }
        return true;
    }

    bool configureBlend(uint32_t value)
    {
        if (!live() || value > 1) return false;
        // Modern RVA 0x2b7d / 0x316d use SRC_ALPHA with ONE_MINUS_SRC_ALPHA / ONE.
        blend = value ? additiveAlphaBlend : sourceAlphaBlend;
        return true;
    }

    bool configureCull(uint32_t value)
    {
        if (!live() || value != 1) return false;
        cull = value; // Modern RVA 0x2f0f: grCullMode(GR_CULL_NEGATIVE).
        return true;
    }

#ifdef SERVER_1B_LIVE_IPX
    bool configureNativeCullOff()
    {
        if (!live()) return false;
        cull = 0;
        return true;
    }

    bool configureNativeAlphaTest(uint32_t value)
    {
        // Modern (10,2) disables chroma keying in this compositor and selects
        // GREATER. grSstWinOpen supplies reference zero, independently of 10.
        if (!live() || value != 2) return false;
        alphaGreater = true;
        return true;
    }

    void setAlphaReference(uint8_t value) { alphaReference = value; }
    uint8_t getAlphaReference() const { return alphaReference; }
    bool usesGreaterAlphaTest() const { return alphaGreater; }
    auto currentDepthState() const { return depthState; }
#endif

    auto blendFactors() const { return blend; }
    auto cullMode() const { return cull; }

    bool compositePixel(int x, int y, const Rgba& source)
    {
        return compositeSample(x, y, source);
    }

private:
    template<class Sample>
    bool compositeSample(int x, int y, const Sample& source)
    {
        if (!live() || !blend || x < clip.x || x >= clip.x + clip.w ||
            y < clip.y || y >= clip.y + clip.h) return false;
#ifdef SERVER_1B_LIVE_IPX
        if (alphaGreater && source[3] <= alphaReference) return true;
#endif
        auto* image = images[target].get();
        auto* pixel = static_cast<uint8_t*>(image->pixels) + size_t(y) * image->pitch + size_t(x) * source.size();
        const double alpha = source[3] / 255.0;
        const double destination = blend == additiveAlphaBlend ? 1.0 : 1.0 - alpha;
        for (size_t channel = 0; channel < 3; ++channel)
            pixel[channel] = uint8_t(std::min(255L, std::lround(source[channel] * alpha + pixel[channel] * destination)));
        pixel[3] = uint8_t(std::lround(source[3]));
        return true;
    }

public:
    std::optional<Rgba> pixelAt(unsigned buffer, unsigned x, unsigned y) const
    {
        if (!live() || buffer >= images.size() || x >= layout.width || y >= layout.height) return std::nullopt;
        const auto* image = images[buffer].get();
        const auto* pixel = static_cast<const uint8_t*>(image->pixels) + size_t(y) * image->pitch + size_t(x) * 4;
        return Rgba{pixel[0], pixel[1], pixel[2], pixel[3]};
    }

    bool drawLoadingTile(const std::array<LoadingVertex,4>& vertices, const uint8_t* texture, unsigned edge,
                         unsigned pitch)
    {
        if (!texture || !edge || pitch != edge * 2) return false;
        if (!validRectangle(vertices, true, false)) return false;
        paintRectangle(vertices, texture, edge, pitch, false);
        return true;
    }

#ifdef SERVER_1B_LIVE_IPX
    bool drawNativeColorRect(const std::array<LoadingVertex,4>& vertices)
    {
        return drawNativeColorBatch(&vertices, 1);
    }

    bool drawNativeColorBatch(const std::array<LoadingVertex,4>* quads, size_t count)
    {
        if (!quads || !count) return false;
        for (size_t i = 0; i < count; ++i)
            if (!validRectangle(quads[i], false, false)) return false;
        for (size_t i = 0; i < count; ++i)
            paintRectangle(quads[i], nullptr, 0, 0, false);
        return true;
    }

    bool drawGlyphBatch(const std::array<LoadingVertex,4>* quads, size_t count,
                        const uint8_t* atlas, size_t bytes, unsigned format = 11, bool clamped = false)
    {
        constexpr unsigned edge = 256, pitch = edge * 2;
        if (!quads || !count || !atlas || bytes != edge * pitch || (format != 11 && format != 12) ||
            depthState != std::array<uint32_t,3>{1, 7, 0}) return false;
        // Validate the whole batch before committing any color writes.
        for (size_t i = 0; i < count; ++i)
            if ((quads[i][0].color >> 24) != 255 || !validRectangle(quads[i], true, true, clamped))
                return false;
        for (size_t i = 0; i < count; ++i)
            paintRectangle(quads[i], atlas, edge, pitch, true, format);
        return true;
    }

    bool drawMenuTile(const std::array<LoadingVertex,4>& vertices, const uint8_t* texture, size_t bytes)
    {
        constexpr unsigned edge = 64, pitch = 2 * edge;
        const auto& a = vertices[0];
        const auto& c = vertices[2];
        if (!texture || bytes != edge * pitch || depthState != std::array<uint32_t,3>{1, 7, 0} ||
            blend != sourceAlphaBlend || !usesGreaterAlphaTest() || getAlphaReference() != 0 ||
            !validRectangle(vertices, true, true, true) ||
            a.x != std::floor(a.x) || a.y != std::floor(a.y) || c.x - a.x != edge || c.y - a.y != edge ||
            a.s != 0 || a.t != 0 || c.s != 1 || c.t != 1) return false;
        // At exact texel centers this tile has the same samples with point or linear filtering.
        paintRectangle(vertices, texture, edge, pitch, true, 12);
        return true;
    }

    using AxisLine = std::array<LoadingVertex,2>;

    bool drawOpaqueAxisLine(const LoadingVertex& a, const LoadingVertex& b, bool resultsFade = false)
    {
        if (!validOpaqueAxisLine(a, b, resultsFade)) return false;
        paintOpaqueAxisLine(a, b);
        return true;
    }

#ifdef SERVER_2A_AUTHORITY
    bool drawOpaqueMenuGradient(const LoadingVertex& a, const LoadingVertex& b)
    {
        // The Two Players frontend emits untextured axis lines with vertex color.
        auto first = a, last = b;
        first.s = first.t = last.s = last.t = 0;
        last.color = first.color;
        if ((b.color >> 24) != 255 || !validOpaqueAxisLine(first, last)) return false;
        paintOpaqueAxisLine(a, b);
        return true;
    }
#endif

    bool drawOpaqueAxisBatch(const AxisLine* lines, size_t count)
    {
        if (!lines || !count) return false;
        for (size_t i = 0; i < count; ++i)
            if (!validOpaqueAxisLine(lines[i][0], lines[i][1])) return false;
        for (size_t i = 0; i < count; ++i)
            paintOpaqueAxisLine(lines[i][0], lines[i][1]);
        return true;
    }

private:
    bool validOpaqueAxisLine(const LoadingVertex& a, const LoadingVertex& b, bool resultsFade = false) const
    {
        constexpr float panelQ = 1.f - 1.f / 65536.f;
        // The Results rule carries finite texture coordinates even with no texture bound.
        const bool resultsRule = resultsFade && a.q == 0x1.0001p-16f &&
            a.secondary == 0 && b.secondary == 0;
        if (!live() || blend != sourceAlphaBlend || depthState != std::array<uint32_t,3>{1, 7, 0} ||
            a.color != b.color || (a.color >> 24) != 255 ||
            (a.q != panelQ && a.q != 1.f && !resultsRule) || a.q != b.q ||
            !std::isfinite(a.z) || a.z < 0 || a.z > panelQ || a.z != b.z) return false;
        for (const auto& v : {a, b}) {
            if (!std::isfinite(v.x) || !std::isfinite(v.y) ||
                v.x < 0 || v.x > layout.width || v.y < 0 || v.y > layout.height ||
                v.x != std::floor(v.x) || v.y != std::floor(v.y) ||
                !std::isfinite(v.s) || !std::isfinite(v.t) ||
                (!resultsRule && (v.s != 0 || v.t != 0))) return false;
        }
        return a.y == b.y || a.x == b.x;
    }

    void paintOpaqueAxisLine(const LoadingVertex& a, const LoadingVertex& b)
    {
        const bool horizontal = a.y == b.y;
        const auto [lo, hi] = horizontal ? std::minmax(a.x, b.x) : std::minmax(a.y, b.y);
        // The half-pixel strip includes the lower-left edge in GL coordinates.
        // With the EA top-left origin, integer horizontal centers occupy y,
        // while integer vertical centers occupy x - 1.
        const int fixed = horizontal ? int(a.y) : int(a.x) - 1;
        const int crossBegin = horizontal ? clip.y : clip.x;
        const int crossEnd = crossBegin + (horizontal ? clip.h : clip.w);
        if (fixed < crossBegin || fixed >= crossEnd) return;
        const int begin = horizontal ? clip.x : clip.y;
        const int end = begin + (horizontal ? clip.w : clip.h);
        const Rgba source{uint8_t(a.color >> 16), uint8_t(a.color >> 8), uint8_t(a.color), 255};
        for (int p = std::max(int(lo), begin); p < std::min(int(hi), end); ++p) {
#ifdef SERVER_2A_AUTHORITY
            if (a.color != b.color) {
                const auto start = horizontal ? a.x : a.y;
                const auto finish = horizontal ? b.x : b.y;
                const auto t = (float(p) + 0.5f - start) / (finish - start);
                auto channel = [&](unsigned shift) {
                    const float x = (a.color >> shift) & 255;
                    const float y = (b.color >> shift) & 255;
                    return uint8_t(std::lround(x + t * (y - x)));
                };
                compositePixel(horizontal ? p : fixed, horizontal ? fixed : p,
                               {channel(16), channel(8), channel(0), 255});
                continue;
            }
#endif
            compositePixel(horizontal ? p : fixed, horizontal ? fixed : p, source);
        }
    }
#endif

private:
    bool validRectangle(const std::array<LoadingVertex,4>& vertices, bool textured, bool glyph,
                        bool clamped = false) const
    {
        // This positively wound rectangle also passes with culling disabled.
        if (!live() || !blend || !cull ||
            *cull > 1 || depthState[1] != 7 || depthState[2]) return false;
        const auto& [a, b, c, d] = vertices;
        for (const auto& v : vertices) {
            if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
                !std::isnormal(v.q) || v.q <= 0 || v.q != a.q || v.z < 0 || v.z > 1 || v.z != a.z ||
                (textured && (v.color != (glyph ? a.color : 0xffffffff) ||
                              !std::isfinite(v.s) || !std::isfinite(v.t)))) return false;
            if (glyph && (v.z > 1.f - 1.f / 65536.f ||
                          std::abs(v.x - std::floor(v.x) - .5f) < .01f ||
                          std::abs(v.y - std::floor(v.y) - .5f) < .01f)) return false;
        }
        // The two triangles Modern emits, (a,b,c) and (c,d,a), cover this
        // positive-area rectangle once. UVs vary independently on the axes.
        if (a.x != d.x || b.x != c.x || a.y != b.y || c.y != d.y ||
            a.x < 0 || a.y < 0 || c.x > layout.width || c.y > layout.height || c.x <= a.x || c.y <= a.y)
            return false;
        if (textured && (a.s != d.s || b.s != c.s || a.t != b.t || c.t != d.t ||
            a.s < 0 || c.s > 1 || a.t < 0 || c.t > 1 || c.s < a.s || c.t < a.t ||
            ((!glyph || !clamped) && (c.s == a.s || c.t == a.t)))) return false;
        // Inside the texture, point sampling is the same for repeat and clamp.
        return !glyph || clamped || (c.s < 1 && c.t < 1);
    }

    void paintRectangle(const std::array<LoadingVertex,4>& vertices, const uint8_t* texture,
                        unsigned edge, unsigned pitch, bool glyph, unsigned format = 11)
    {
        const auto& [a, b, c, d] = vertices;
        const auto begin = [](float coordinate) { return int(std::ceil(double(coordinate) - 0.5)); };
        const int left = std::max(clip.x, begin(a.x)), right = std::min(clip.x + clip.w, begin(c.x));
        const int top = std::max(clip.y, begin(a.y)), bottom = std::min(clip.y + clip.h, begin(c.y));
        if (!texture) {
            const auto channels = [](uint32_t argb) {
                return Rgba{uint8_t(argb >> 16),uint8_t(argb >> 8),uint8_t(argb),uint8_t(argb >> 24)};
            };
            const auto ca = channels(a.color), cb = channels(b.color);
            const auto cc = channels(c.color), cd = channels(d.color);
            for (int y = top; y < bottom; ++y) {
                const double v = (y + 0.5 - a.y) / (double(c.y) - a.y);
                for (int x = left; x < right; ++x) {
                    const double u = (x + 0.5 - a.x) / (double(c.x) - a.x);
                    // Same diagonal and screen-linear color as Modern. Keep
                    // fractional alpha through GREATER and blend.
                    std::array<double,4> color;
                    for (unsigned i = 0; i < color.size(); ++i)
                        color[i] = ca[i] * (1.0 - std::max(u, v)) + cc[i] * std::min(u, v) +
                                   cb[i] * std::max(u - v, 0.0) + cd[i] * std::max(v - u, 0.0);
                    compositeSample(x, y, color);
                }
            }
            return;
        }
        const auto texCoord = [edge](int coordinate, double start, double end, double st0, double st1) {
            const double st = st0 + ((coordinate + 0.5 - start) / (end - start)) * (st1 - st0);
            return std::clamp(int(st * edge), 0, int(edge) - 1);
        };
        const auto unorm5 = [](unsigned channel) { return uint8_t((channel * 255 + 15) / 31); };
        for (int y = top; y < bottom; ++y) {
            const auto* row = texture + size_t(texCoord(y, a.y, c.y, a.t, c.t)) * pitch;
            for (int x = left; x < right; ++x) {
                const size_t offset = size_t(texCoord(x, a.x, c.x, a.s, c.s)) * 2;
                const unsigned word = row[offset] | (unsigned(row[offset + 1]) << 8);
                const bool argb4444 = format == 12;
                const unsigned mask = argb4444 ? 15 : 31, bits = argb4444 ? 4 : 5;
                const unsigned r = (word >> (2 * bits)) & mask, g = (word >> bits) & mask, b = word & mask;
                const uint8_t alpha = argb4444 ? uint8_t((word >> 12) * 17) : uint8_t((word >> 15) * 255);
                if (glyph) {
                    const double texturedAlpha = alpha * double(a.color >> 24) / 255.0;
                    const std::array<double,4> color{r * ((a.color >> 16) & 255) / double(mask),
                        g * ((a.color >> 8) & 255) / double(mask), b * (a.color & 255) / double(mask), texturedAlpha};
                    compositeSample(x, y, color);
                } else {
                    compositePixel(x, y, {unorm5(r), unorm5(g), unorm5(b), alpha});
                }
            }
        }
    }

public:
    unsigned currentBuffer() const { return target; }
    const void* currentPixels() const { return live() ? images[target]->pixels : nullptr; }

#ifdef SERVER_1B_LIVE_IPX
    SDL_Rect clipRectangle() const { return clip; }

    uint8_t* rgbaRow(unsigned buffer, unsigned row)
    {
        if (!live() || buffer >= images.size() || row >= layout.height) return nullptr;
        const auto* image = images[buffer].get();
        return static_cast<uint8_t*>(image->pixels) + size_t(row) * image->pitch;
    }
#endif

    bool setClip(uint32_t l, uint32_t t, uint32_t r, uint32_t b)
    {
        if (!live() || l >= r || t >= b || r > layout.width || b > layout.height) return false;
        const SDL_Rect next{int(l), int(t), int(r-l), int(b-t)};
        if (!SDL_SetSurfaceClipRect(images[0].get(), &next) ||
            !SDL_SetSurfaceClipRect(images[1].get(), &next)) return false;
        clip = next;
        return true;
    }

    bool clear(uint32_t color)
    {
        if (!live()) return false;
        auto* image = images[target].get();
        const auto packed = SDL_MapSurfaceRGBA(image, (color >> 16) & 255, (color >> 8) & 255, color & 255, 0);
        if (!SDL_FillSurfaceRect(image, nullptr, packed)) return false;
        if (depthState[0] && depthState[2]) {
            for (int row = clip.y; row < clip.y + clip.h; ++row)
                std::fill_n(depth.get() + size_t(row) * layout.width + clip.x, clip.w, uint16_t(0xffff));
        }
        ++clears;
        return true;
    }

    bool flip()
    {
        if (!live()) return false;
        std::swap(images[0], images[1]);
        ++presents;
        return true;
    }

    bool uniform(unsigned buffer, const std::array<uint8_t,4>& rgba) const
    {
        if (!live() || buffer >= images.size()) return false;
        const auto* pixels = static_cast<const uint8_t*>(images[buffer]->pixels);
        for (size_t offset = 0; offset < layout.rgbaBytes; offset += rgba.size())
            if (!std::equal(rgba.begin(), rgba.end(), pixels + offset)) return false;
        return true;
    }

    bool depthCleared() const
    {
        return depth && std::all_of(depth.get(), depth.get() + size_t(layout.width) * layout.height,
                                    [](uint16_t value) { return value == 0xffff; });
    }

    void close()
    {
        for (auto& image : images) image.reset();
        depth.reset();
        layout = {};
        blend.reset();
        cull.reset();
#ifdef SERVER_1B_LIVE_IPX
        alphaGreater = false;
        alphaReference = 0;
#endif
    }
};
}
