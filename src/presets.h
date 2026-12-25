#pragma once
//
// presets.h
//
// Presets are adjustable starting points. Pause restores the normal display.
// Editing inverts the screen colors with adjustable temperature and brightness. Reading optionally
// enables grayscale through the platform color-filter backend.
// Each adjustable preset remembers its own slider values.

#include <string>
#include <vector>

namespace careueyes {

struct Preset {
    std::string name;
    int kelvin;             // ignored for Pause
    int brightnessPct;      // ignored for Pause
    bool isPause = false;
    bool invert = false;
    bool grayscale = false;
};

inline constexpr int kCustomKelvin = 5500;
inline constexpr int kCustomBrightnessPct = 80;
inline constexpr int kNightKelvin = 3000;
inline constexpr int kNightBrightnessPct = 60;

inline const std::vector<Preset>& builtinPresets() {
    static const std::vector<Preset> presets = {
        {"Pause",   6500, 100, true,  false, false},
        {"Health",  4000, 75,  false, false, false},
        {"Game",    6500, 90,  false, false, false},
        {"Movie",   6500, 80,  false, false, false},
        {"Office",  5000, 80,  false, false, false},
        {"Editing", 6500, 100, false, true,  false},
        {"Reading", 4500, 65,  false, false, false},
        {"Custom",  kCustomKelvin, kCustomBrightnessPct, false, false, false},
    };
    return presets;
}

} // namespace careueyes

