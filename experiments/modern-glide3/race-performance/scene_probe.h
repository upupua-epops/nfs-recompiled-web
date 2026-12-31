#pragma once
#include "race_scope.h"

namespace scene_probe {
template<class App>
uint32_t word(App& app, uint32_t address) {
    return race_scope::read(app,address);
}
}
