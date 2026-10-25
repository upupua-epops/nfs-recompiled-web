#ifndef LIB_AUDIO_H_
#define LIB_AUDIO_H_
#include <lib/winapp.h>
#include <lib/memmap.h>
#include <SDL3/SDL.h>
#include <memory>


namespace win32
{

class AudioBuffer;
struct AudioPlaybackState;

class AudioDevice : public GenericResource
{
public:
    AudioDevice();
    ~AudioDevice();

    void play(AudioBuffer* buffer);
    void stop(AudioBuffer* buffer);
    SDL_AudioStream* stream() const;

private:
#ifdef NFS_AUDIO_LIFECYCLE_TEST
    friend size_t audioTestPlayingCount(const AudioDevice&);
    friend bool audioTestContains(const AudioDevice&, const AudioBuffer*);
#endif
    static void audioCallback22050(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount);

private:
    friend class AudioBuffer;
    std::shared_ptr<AudioPlaybackState> m_playback;
};

class AudioBuffer : public GenericResource
{
    friend class AudioDevice;
    friend struct AudioPlaybackState;
#ifdef NFS_AUDIO_LIFECYCLE_TEST
    friend const x86::reg8* audioTestPCM(const AudioBuffer&);
#endif
public:
    AudioBuffer(AudioDevice* device, WinApplication* app, x86::reg32 bufferSize);
    ~AudioBuffer();

    x86::reg32 bufferSize() const;
    void play();
    void stop();
    x86::reg32 lock();
    void unlock(x86::reg32 bufferWritten, x86::reg32 offset = 0);
    x86::reg32 playStart() const;
    x86::reg32 playStop() const;
    x86::reg32 getBackBuffer() const    { return m_bufferMap->getBlockStart(); }
    bool primary() const                { return m_primary; }

private:
    void audioCallback22050(x86::reg8* stream, int len);

private:
    std::shared_ptr<AudioPlaybackState> m_playback;
    x86::reg32      m_bufferSize;
    MemMap*         m_memmap;
    MemMap*         m_bufferMap;
    x86::sreg16*    m_buffer;
    x86::reg8*      m_staging;
    x86::reg32      m_playStart;
    x86::reg32      m_playStop;
    bool            m_primary;
};

}

#endif /*!LIB_AUDIO_H_*/
