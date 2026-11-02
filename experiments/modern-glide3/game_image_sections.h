#pragma once
#include <lib/memmap.h>
// Called by the reproducible, verified constructor adapter before heap setup.
std::vector<win32::Section> glide3GameSections(std::vector<win32::Section> original);
