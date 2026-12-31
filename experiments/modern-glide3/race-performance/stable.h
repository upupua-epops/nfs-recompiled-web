#pragma once
#include "split.h"
#include <array>
#include <utility>

namespace stable {

struct Image { uint32_t owner=0; bool complete=true; };
inline thread_local std::array<Image,2> images{};
inline thread_local uint32_t sequence=0, live=0, completedPauseFrame=0;
inline thread_local bool selected=false, hasView=false;

inline void resetImages() { images={}; }
inline bool mayPublish(unsigned buffer) { return buffer<images.size() && images[buffer].complete; }
inline void written(unsigned buffer) {
    if (live && buffer<images.size() && images[buffer].owner!=live)
        images[buffer]={live,false};
}
inline void notePauseFrameDrawn() {
    if (live && hasView && !selected) completedPauseFrame=live;
}
inline void pauseSwap(bool nativePause) {
    if (nativePause && live && !selected && completedPauseFrame==live && images[1].owner==live)
        images[1].complete=true;
}
struct Proof {
    template<class App>
    explicit Proof(App& app) {
        if (!race_scope::worldView(app)) return;
        live=++sequence;
        hasView=false;
        selected=scene_split::omit;
    }
    void finish() const {
        if (!live || !hasView || selected) return;
        for (auto& image:images) if (image.owner==live) image.complete=true;
    }
    ~Proof() { live=0; }
};
inline void view(unsigned bit) {
    if (live && bit) hasView=true;
}
inline void triangle(unsigned, unsigned buffer) { written(buffer); }
inline void swap(unsigned, unsigned) { std::swap(images[0],images[1]); }

} // namespace stable
