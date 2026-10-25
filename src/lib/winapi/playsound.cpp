#include <winapi/winmm.h>
#include <lib/playsound.h>
#include <atomic>
#include <cstring>
#include <memory>
#include <mutex>

namespace win32 { namespace winmm {
namespace {
std::mutex soundMutex;
bool failed(const char* reason, DWORD address, DWORD flags) {
    SDL_LogError(SDL_LOG_CATEGORY_AUDIO,
            "[PlaySoundA] %s; sound=0x%x flags=0x%x; returning FALSE; SDL error=\"%s\"",
            reason, address, flags, SDL_GetError());
    return false;
}
}
BOOL PlaySoundA(WinApplication* app, x86::CPU& cpu, Packed<const void> sound,
                HMODULE module, DWORD flags) {
    NFS2_USE(cpu);
    std::lock_guard<std::mutex> lock(soundMutex);
    DWORD address = sound;
    if (!app || module) return failed("unsupported module", address, flags);
    auto* playing = dynamic_cast<PlaySoundStream*>(app->getResource(app->playSoundHandle));
    if (!address && !flags) {
        if (playing) { SDL_DestroyAudioStream(playing->stream); playing->stream = nullptr; }
        return true;
    }
    // The verified Modern caller uses exactly ASYNC | NODEFAULT | MEMORY (7).
    // Other modes, including NOSTOP and LOOP, fail without interrupting a sound.
    if (flags != 7) return failed("unsupported mode (requires ASYNC|NODEFAULT|MEMORY)", address, flags);
    // Only resident resource memory is needed by that caller. Bound every read;
    // arbitrary allocated memory and other PE modules are not claimed supported.
    auto section = app->resourceSection();
    if (address < section.baseAddress || address - section.baseAddress > section.size ||
        section.size - (address - section.baseAddress) < 12)
        return failed("sound is outside resident resource memory", address, flags);
    auto* bytes = &app->getMemory<x86::reg8>(address);
    auto u16 = [&](unsigned n) { return unsigned(bytes[n]) | unsigned(bytes[n+1]) << 8; };
    auto u32 = [&](unsigned n) { return uint32_t(bytes[n]) | uint32_t(bytes[n+1]) << 8 |
                                      uint32_t(bytes[n+2]) << 16 | uint32_t(bytes[n+3]) << 24; };
    if (std::memcmp(bytes, "RIFF", 4) || std::memcmp(bytes+8, "WAVE", 4))
        return failed("not a RIFF/WAVE image", address, flags);
    uint64_t total = uint64_t(u32(4)) + 8;
    if (total < 12 || total > section.size - (address - section.baseAddress))
        return failed("RIFF bounds exceed resident data", address, flags);
    unsigned format = 0, data = 0, dataSize = 0;
    uint64_t n = 12;
    for (; n + 8 <= total;) {
        unsigned length = u32(unsigned(n+4));
        if (uint64_t(length) > total - n - 8) return failed("invalid WAVE chunk bounds", address, flags);
        if (!std::memcmp(bytes+n, "fmt ", 4)) {
            if (format || length < 16) return failed("invalid/duplicate format chunk", address, flags);
            format = unsigned(n+8);
        } else if (!std::memcmp(bytes+n, "data", 4)) {
            if (data) return failed("duplicate data chunk", address, flags);
            data = unsigned(n+8); dataSize = length;
        }
        n += 8 + uint64_t(length) + (length & 1);
        if (n > total) return failed("missing chunk padding", address, flags);
    }
    if (n != total) return failed("incomplete trailing chunk", address, flags);
    if (!format || !data || !dataSize || dataSize > 0x7fffffff)
        return failed("missing/empty PCM data", address, flags);
    unsigned channels = u16(format+2), rate = u32(format+4), bits = u16(format+14);
    if (u16(format) != 1 || (channels != 1 && channels != 2) ||
        (bits != 8 && bits != 16) || rate < 8000 || rate > 48000 ||
        u16(format+12) != channels * (bits/8) ||
        u32(format+8) != rate * channels * (bits/8) || dataSize % (channels * (bits/8)))
        return failed("unsupported or inconsistent PCM format", address, flags);
    if (!(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO))
        return failed("audio subsystem is not initialized", address, flags);
    SDL_AudioSpec spec{bits == 8 ? SDL_AUDIO_U8 : SDL_AUDIO_S16LE, int(channels), int(rate)};
    std::unique_ptr<SDL_AudioStream, decltype(&SDL_DestroyAudioStream)> candidate(
        SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr), SDL_DestroyAudioStream);
    if (!candidate || !SDL_PutAudioStreamData(candidate.get(), bytes+data, int(dataSize)) ||
        !SDL_FlushAudioStream(candidate.get())) return failed("queueing audio failed", address, flags);
    // SDL_PutAudioStreamData copies PCM into SDL-owned storage synchronously.
    // No pointer into guest memory is retained by asynchronous playback.
    if (!playing) {
        playing = new PlaySoundStream;
        app->playSoundHandle = app->allocateResource(playing);
    }
    SDL_DestroyAudioStream(playing->stream);
    playing->stream = nullptr;
    if (!SDL_ResumeAudioStreamDevice(candidate.get())) return failed("starting audio failed", address, flags);
    playing->stream = candidate.release();
    static std::atomic<unsigned> successes{0};
    if (successes.fetch_add(1, std::memory_order_relaxed) < 8)
        SDL_Log("[PlaySoundA] queued async PCM: bytes=%u channels=%u rate=%u bits=%u thread=%llu",
                dataSize, channels, rate, bits, static_cast<unsigned long long>(SDL_GetCurrentThreadID()));
    return true;
}
}}
