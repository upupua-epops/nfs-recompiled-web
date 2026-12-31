#pragma once
#include <cstdint>

namespace race_scope {

template<class App>
uint32_t read(App& app, uint32_t address) {
    return app.template getMemory<uint32_t>(address);
}

template<class App>
bool ipx(App& app) {
    return read(app, 0x6fd3b0) == 4 && read(app, 0x7a22e0) == 3;
}

template<class App>
bool worldView(App& app) {
    return (read(app, 0x6fd3b0) <= 1 || ipx(app)) &&
        read(app, 0x6fd3a0) <= 1 && read(app, 0x7d3680) && !read(app, 0x7d369c);
}

template<class App>
bool canReduce(App& app) {
    return worldView(app) && !read(app, 0x7d36a0) &&
        !read(app, 0x7d36a8) && !read(app, 0x7a2778);
}

// EA's target is inclusive. The loop advances the cursor after the world
// update. Sample its maximum before the corresponding work is drained.
template<class App>
unsigned pendingWorldTicks(App& app) {
    const auto delta = int32_t(read(app, 0x7d36ac) - read(app, 0x7d36b0));
    return delta >= 0 ? unsigned(delta) + 1 : 0;
}

} // namespace race_scope
