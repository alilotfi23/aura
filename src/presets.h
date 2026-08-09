#pragma once
//
// presets.h
//
// The row of preset buttons in the reference screenshot (Health, Game,
// Movie, Office, Editing, Reading, Custom) are named (Kelvin, brightness%)
// pairs, cross-checked against screenshots of the real CareUEyes app.
// "Pause" is a pseudo-preset meaning "use normal display settings"
// (identity ramp / feature disabled).
//
// Editing and Reading do more than shift temperature/brightness:
//   - Editing also INVERTS the screen (white<->black), which we can do
//     with the existing gamma-ramp backend (see gamma_ramp.h's
//     buildInvertedGammaRamp).
//   - Reading also converts the screen to GRAYSCALE (E-ink look), which a
//     per-channel gamma ramp cannot do (it can't blend R/G/B into
//     luminance). This needs a separate color-filter mechanism - see
//     gamma/color_filter_backend.h.
//
// "Custom" is also special: unlike the other seven, it is NOT a fixed
// value. Its kelvin/brightnessPct fields below are only the fallback used
// on the very first run (before the user has ever manually adjusted a
// slider). At runtime, MainWindow overrides it with whatever the user
// last set manually - see main_window.cpp's applyPreset() (the isCustom
// branch) and commonSliderChange (which keeps that remembered value up to
// date on every manual drag). It's also persisted via QSettings, so it
// survives restarts - see loadSettings()/saveSettings().
//
#include <string>
#include <vector>

namespace careueyes {

struct Preset {
    std::string name;
    int kelvin;             // ignored for Pause
    int brightnessPct;      // ignored for Pause
    bool isPause = false;
    bool invert = false;    // Editing: true screen inversion via gamma ramp
    bool grayscale = false; // Reading: true desaturation via color filter
};

inline const std::vector<Preset>& builtinPresets() {
    static const std::vector<Preset> presets = {
        {"Pause",   6500, 100, true,  false, false},
        {"Health",  2300, 100, false, false, false},
        {"Game",    6500, 90,  false, false, false},
        {"Movie",   6000, 90,  false, false, false},
        {"Office",  5500, 85,  false, false, false},
        {"Editing", 6500, 85,  false, true,  false},
        {"Reading", 2650, 84,  false, false, true},
        {"Custom",  5500, 90,  false, false, false},
    };
    return presets;
}

} // namespace careueyes

