#ifndef LIB_PLAYSOUND_H
#define LIB_PLAYSOUND_H
#include <lib/winapp.h>
namespace win32 {
class PlaySoundStream : public GenericResource {
public:
    SDL_AudioStream* stream = nullptr;
    ~PlaySoundStream() override { SDL_DestroyAudioStream(stream); }
};
}
#endif
