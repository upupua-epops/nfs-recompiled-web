#pragma once
// This host-side stimulus stays in the NET-SERVER-1B checkout.
#include <SDL3/SDL.h>
#include <cstdint>
#include <cstdio>

namespace server_1b_input {
struct Axes { Sint16 steer, throttle; };
constexpr Axes program(uint32_t ordinal) {
    return {ordinal >= 151 && ordinal < 164 ? Sint16(-32767) : Sint16(0),
            ordinal >= 118 && ordinal < 179 ? Sint16(-32767) : Sint16(0)};
}
inline SDL_Joystick* device = nullptr;
inline bool enabled = false;
inline thread_local bool nativePoll = false;
inline thread_local uint32_t ordinal = 0;
inline uint32_t origin = 0;
inline bool haveOrigin = false;

inline bool attach() {
    if (!SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1")) return false;
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.name = "NET-SERVER-1B virtual input";
    desc.naxes = 2;
    desc.nbuttons = 2;
    const auto id = SDL_AttachVirtualJoystick(&desc);
    device = id ? SDL_OpenJoystick(id) : nullptr;
    if (device) std::printf("[server-1b-input] SDL virtual joystick attached id=%u\n", id);
    return device;
}

struct NativeSample {
    bool previous = nativePoll;
    uint32_t previousOrdinal = ordinal;
    NativeSample(uint32_t rawOrdinal, bool go, bool authorized, unsigned comparisonSlot = 2) {
        nativePoll = authorized && device;
        if (!nativePoll) return;
        if (comparisonSlot < 2) {
            // Use the native sample number on both arms. The remote driver
            // starts its acceleration and turn 80 samples before the HOST.
            ordinal = go && rawOrdinal >= 256 ? rawOrdinal - 256 + 80 * comparisonSlot : 0;
            return;
        }
        if (!go) haveOrigin = false;
        if (go && !haveOrigin) { origin = rawOrdinal; haveOrigin = true; }
        ordinal = haveOrigin && go && rawOrdinal >= origin ? rawOrdinal-origin : 0;
    }
    ~NativeSample() { nativePoll = previous; ordinal = previousOrdinal; }
};

inline bool publish(SDL_Joystick* requested) {
    if (!nativePoll || requested != device) return true;
    const auto desired = program(ordinal);
    if (!SDL_SetJoystickVirtualAxis(device,0,desired.steer) ||
        !SDL_SetJoystickVirtualAxis(device,1,desired.throttle)) return false;
    SDL_UpdateJoysticks();
    const auto steer = SDL_GetJoystickAxis(device,0);
    const auto throttle = SDL_GetJoystickAxis(device,1);
    // One sample per axis transition from the real reader, plus its first call.
    static thread_local bool observed = false;
    static thread_local Axes previous{};
    if (!observed || previous.steer != steer || previous.throttle != throttle) {
        std::printf("[server-1b-input] native joystick read id=%u ordinal=%u steer=%d throttle=%d\n",
                    SDL_GetJoystickID(device),ordinal,steer,throttle);
        observed = true;
        previous = {steer,throttle};
    }
    return steer==desired.steer && throttle==desired.throttle;
}
}
