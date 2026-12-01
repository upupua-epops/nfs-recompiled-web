#pragma once

// Compiled only into the isolated browser fixture. The fixture feeds a
// result to the career evaluator and leaves EA's race state and saves alone.
namespace addon_garage {

inline void finish(win32::WinApplication* app);

inline bool testResultScreen(win32::WinApplication* app, bool alreadyOnScreen)
{
    if (!equals(app, menuName(app), "garageqa"))
        return false;
    if (!alreadyOnScreen) {
        addon_career::remember({'K', 2, 0, 0, 0}, 1);
        finish(app);
    }
    return true;
}

} // namespace addon_garage
