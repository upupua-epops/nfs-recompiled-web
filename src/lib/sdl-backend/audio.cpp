#include <lib/webperformance.h>
#include <lib/audio.h>
#include <lib/mutex.h>
#include <SDL3/SDL.h>
#include <vector>
#include <algorithm>
#include <mutex>
#include <cstring>
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
#include <atomic>
#include <emscripten/emscripten.h>
#endif

namespace win32
{

#ifdef NFS_GLIDE3_TOUCH_PREVIEW
namespace {
std::atomic<int> gameVolume{100};
}
extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_touch_game_volume(int percent) {
    if (percent < 0 || percent > 100 || percent % 20 != 0) return false;
    gameVolume.store(percent, std::memory_order_relaxed);
    return true;
}
#endif

// Shared by device and buffers: app teardown may delete the device handle
// first. The stream/callback storage must outlive every attached buffer.
struct AudioPlaybackState {
    SDL_AudioStream* stream = nullptr;
    std::mutex controls; // Worker control calls only; never acquired by callback.
    std::vector<AudioBuffer*> playing;
    ~AudioPlaybackState() { SDL_DestroyAudioStream(stream); }
    void play(AudioBuffer* buffer) {
        std::lock_guard<std::mutex> control(controls);
        NFS2_ASSERT(SDL_LockAudioStream(stream));
        bool start = playing.empty();
        if (std::find(playing.begin(), playing.end(), buffer) == playing.end())
            playing.push_back(buffer);
        SDL_UnlockAudioStream(stream);
        // SDL's device lock precedes its stream lock in the callback. Never
        // acquire the device lock or proxy a device operation while holding
        // the stream lock. Serialize control decisions separately instead.
        if (start) NFS2_ASSERT(SDL_ResumeAudioDevice(SDL_GetAudioStreamDevice(stream)));
    }
    void stop(AudioBuffer* buffer) {
        std::lock_guard<std::mutex> control(controls);
        NFS2_ASSERT(SDL_LockAudioStream(stream));
        playing.erase(std::remove(playing.begin(), playing.end(), buffer), playing.end());
        bool pause = playing.empty();
        SDL_UnlockAudioStream(stream);
        if (pause) NFS2_ASSERT(SDL_PauseAudioDevice(SDL_GetAudioStreamDevice(stream)));
    }
};

#ifdef NFS_AUDIO_LIFECYCLE_TEST
// Present only in the separately compiled test object, never in game builds.
bool audioTestBorrowed(AudioBuffer*);
void audioTestCallbackExited();
const x86::reg8* audioTestPCM(const AudioBuffer& buffer) { return reinterpret_cast<const x86::reg8*>(buffer.m_buffer); }
size_t audioTestPlayingCount(const AudioDevice& device) { return device.m_playback->playing.size(); }
bool audioTestContains(const AudioDevice& device, const AudioBuffer* buffer) {
    auto& playing = device.m_playback->playing;
    return std::find(playing.begin(), playing.end(), buffer) != playing.end();
}
#endif

static const x86::reg32 s_channelCount = 2;
static const x86::reg32 s_sampleCount = 4096;
static const x86::reg32 s_sampleSize = s_sampleCount * s_channelCount;

AudioDevice::AudioDevice()
    :   m_playback(std::make_shared<AudioPlaybackState>())
{
    SDL_AudioSpec audioSpec;
    audioSpec.format   = SDL_AUDIO_S16;
    audioSpec.channels = s_channelCount;
    audioSpec.freq     = 22050;
    m_playback->stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
        &audioSpec,
        &audioCallback22050,
        m_playback.get());
    if (!m_playback->stream) SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "DirectSound stream creation failed: %s", SDL_GetError());
    NFS2_ASSERT(m_playback->stream);
}

AudioDevice::~AudioDevice() = default;

SDL_AudioStream* AudioDevice::stream() const { return m_playback->stream; }
void AudioDevice::play(AudioBuffer* buffer) { m_playback->play(buffer); }
void AudioDevice::stop(AudioBuffer* buffer) { m_playback->stop(buffer); }

void AudioDevice::audioCallback22050(void* userdata, SDL_AudioStream* stream, int additional_amount, int /*total_amount*/)
{
#ifdef NFS_AUDIO_LIFECYCLE_TEST
    struct Exit { ~Exit() { audioTestCallbackExited(); } } exit;
#endif
    webperf::Scope measured(webperf::AudioFeed);
    webperf::add(webperf::AudioRequestedBytes, additional_amount);
    auto* audio = static_cast<AudioPlaybackState*>(userdata);
    std::vector<x86::reg8> buffer(additional_amount, 0);
    for (std::vector<AudioBuffer*>::iterator it = audio->playing.begin();
        it != audio->playing.end();
        ++it)
    {
#ifdef NFS_AUDIO_LIFECYCLE_TEST
        // A barrier after borrowing the actual list entry. The unsafe-baseline
        // probe returns before dereferencing an invalidated entry/iterator.
        if (!audioTestBorrowed(*it)) return;
#endif
        (*it)->audioCallback22050(buffer.data(), additional_amount);
    }
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
    // Music and effects already share the DirectSound mix. Apply the gain
    // once to its PCM; browser voice uses its own media elements.
    const int percent = gameVolume.load(std::memory_order_relaxed);
    if (percent != 100) {
        for (size_t i = 0; i + sizeof(int16_t) <= buffer.size(); i += sizeof(int16_t)) {
            int16_t sample;
            std::memcpy(&sample, buffer.data() + i, sizeof(sample));
            sample = int16_t(sample * percent / 100);
            std::memcpy(buffer.data() + i, &sample, sizeof(sample));
        }
    }
#endif
    if (!SDL_PutAudioStreamData(stream, buffer.data(), additional_amount))
        SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "SDL_PutAudioStreamData: %s", SDL_GetError());
    else webperf::add(webperf::AudioFedBytes, additional_amount);
    return;
}


AudioBuffer::AudioBuffer(AudioDevice* device, WinApplication* app, x86::reg32 bufferSize)
    :   m_playback(device->m_playback)
    ,   m_bufferSize(bufferSize ? bufferSize : s_sampleSize  * sizeof(x86::sreg16))
    ,   m_memmap(new MemMap(m_bufferSize))
    ,   m_bufferMap(new MemMap(m_bufferSize))
    ,   m_buffer(&app->getMemory<x86::sreg16>(m_memmap->getBlockStart()))
    ,   m_staging(&app->getMemory<x86::reg8>(m_bufferMap->getBlockStart()))
    ,   m_playStart(0)
    ,   m_playStop(0)
    ,   m_primary(bufferSize == 0)
{
}

x86::reg32 AudioBuffer::bufferSize() const
{
    return m_bufferSize;
}

AudioBuffer::~AudioBuffer()
{
    // Wait outside the callback, detach under its stream lock, then free PCM.
    m_playback->stop(this);
    delete m_bufferMap;
    delete m_memmap;
}

void AudioBuffer::play()
{
    m_playback->play(this);
}

void AudioBuffer::stop()
{
    m_playback->stop(this);
}

void AudioBuffer::audioCallback22050(x86::reg8* stream, int len)
{
    x86::sreg16* destData = reinterpret_cast<x86::sreg16*>(stream);
    x86::reg32 start = m_playStart;
    x86::reg32 stop = start + len;
    if (stop > m_playStop)
    {
        webperf::add(webperf::AudioShortBytes, stop-m_playStop);
        webperf::add(webperf::AudioShortEvents);
        stop = m_playStop;
        len = stop - start;
    }
    if (!len) return;
    x86::reg32 bufferStart = (start % m_bufferSize) / sizeof(x86::sreg16);
    x86::reg32 bufferStop = (stop % m_bufferSize) / sizeof(x86::sreg16);
    memset(destData, 0, len);
    if (bufferStop <= bufferStart)
    {
        for (x86::sreg16* data = m_buffer + bufferStart;
             data < m_buffer + m_bufferSize/2;
             ++data, ++destData)
            *destData += *data;
        for (x86::sreg16* data = m_buffer;
             data < m_buffer + bufferStop;
             ++data, ++destData)
            *destData += *data;
    }
    else
    {
        for (x86::sreg16* data = m_buffer + bufferStart;
             data < m_buffer + bufferStop;
             ++data, ++destData)
            *destData += *data;
    }
    m_playStart = stop;
    return;
}

/*void AudioBuffer::audioCallback44100(void *userdata, x86::reg8 *stream, int len)
{
    AudioBuffer* audio = reinterpret_cast<AudioBuffer*>(userdata);
    x86::sreg16* destData = reinterpret_cast<x86::sreg16*>(stream);
    NFS2_ASSERT((len/4) % s_sampleSize == 0);
    for (x86::reg32 chunk = 0; chunk < (len/4) / s_sampleSize; ++chunk)
    {
        x86::CPU cpu;
        cpu.edx = s_sampleCount;
        cpu.eax = audio->m_memmap->getBlockStart();
        cpu.esp = audio->m_memmap->getBlockStart() + audio->m_memmap->getBlockSize() - 4;
        audio->m_app->runThread(cpu, audio->m_bufferCallback);

        x86::sreg16* srcData = audio->m_buffer;
        destData[0] = srcData[0];
        destData[1] = srcData[1];
        destData[2] = (srcData[0] + srcData[2]) / 2;
        destData[3] = (srcData[1] + srcData[3]) / 2;
        for (x86::reg32 i = 1; i < s_sampleCount; i ++)
        {
            destData[i * 4 + 0] = srcData[i * 2];
            destData[i * 4 + 1] = srcData[i * 2 + 1];
            destData[i * 4 + 2] = (srcData[i * 2 - 2] + srcData[i * 2]) / 2;
            destData[i * 4 + 3] = (srcData[i * 2 - 1] + srcData[i * 2 + 1]) / 2;
        }
        destData += s_sampleSize * 2;
    }
    NFS2_ASSERT(reinterpret_cast<x86::reg8*>(destData) == stream + len);
    return;
}*/

x86::reg32 AudioBuffer::lock()
{
    // Guest writes into the existing staging allocation, not callback-visible
    // PCM. Publish only the requested (possibly wrapped) range at Unlock.
    return m_bufferMap->getBlockStart();
}

void AudioBuffer::unlock(x86::reg32 bufferWritten, x86::reg32 offset)
{
    NFS2_ASSERT(offset < m_bufferSize && bufferWritten <= m_bufferSize);
    NFS2_ASSERT(SDL_LockAudioStream(m_playback->stream));
    const auto first = std::min(bufferWritten, m_bufferSize - offset);
    auto* destination = reinterpret_cast<x86::reg8*>(m_buffer);
    std::memcpy(destination + offset, m_staging + offset, first);
    std::memcpy(destination, m_staging, bufferWritten - first);
    webperf::add(webperf::AudioWrittenBytes, bufferWritten);
    m_playStop += bufferWritten;
    SDL_UnlockAudioStream(m_playback->stream);
}

x86::reg32 AudioBuffer::playStart() const
{
    NFS2_ASSERT(SDL_LockAudioStream(m_playback->stream));
    auto result = m_playStart;
    SDL_UnlockAudioStream(m_playback->stream);
    return result;
}

x86::reg32 AudioBuffer::playStop() const
{
    NFS2_ASSERT(SDL_LockAudioStream(m_playback->stream));
    auto result = m_playStop;
    SDL_UnlockAudioStream(m_playback->stream);
    return result;
}

}
