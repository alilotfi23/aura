#pragma once
//
// gamma_ramp.h
//
// Builds a 256-entry, 16-bit-per-channel gamma ramp from color-temperature
// and brightness settings. This is platform-agnostic; the Windows and X11
// backends just hand this data to their respective OS gamma APIs.
//
#include <array>
#include <cstdint>
#include "color_temp.h"

namespace careueyes {

struct GammaRamp {
    std::array<uint16_t, 256> red{};
    std::array<uint16_t, 256> green{};
    std::array<uint16_t, 256> blue{};
};

// kelvin: desired color temperature (1000-25000K)
// brightness: 0.0 - 1.0 (1.0 = "100%", matches the slider in the screenshot)
inline GammaRamp buildGammaRamp(int kelvin, float brightness) {
    brightness = clampf(brightness, 0.0f, 1.0f);
    const RGBFactors base = kelvinToRGBFactors(kelvin);
    const RGBFactors f = applyBrightness(base, brightness);

    GammaRamp ramp;
    for (int i = 0; i < 256; ++i) {
        const float v = static_cast<float>(i) / 255.0f;
        ramp.red[i]   = static_cast<uint16_t>(clampf(v * 65535.0f * f.r, 0.0f, 65535.0f));
        ramp.green[i] = static_cast<uint16_t>(clampf(v * 65535.0f * f.g, 0.0f, 65535.0f));
        ramp.blue[i]  = static_cast<uint16_t>(clampf(v * 65535.0f * f.b, 0.0f, 65535.0f));
    }
    return ramp;
}

// Identity ramp: used to restore normal display state ("Reset" button / on exit).
inline GammaRamp identityRamp() {
    GammaRamp ramp;
    for (int i = 0; i < 256; ++i) {
        const uint16_t v = static_cast<uint16_t>(i * 257); // 0..65535 in 256 steps
        ramp.red[i] = ramp.green[i] = ramp.blue[i] = v;
    }
    return ramp;
}

// Inverted ramp: each channel maps input i to (255-i)'s value, still tinted
// by color temperature/brightness. This is how "Editing" mode's white<->black
// inversion works - a descending per-channel curve is still just a 1D LUT,
// so the existing gamma-ramp mechanism handles it with no new OS API needed.
// (Contrast with grayscale/desaturation, which needs to blend R/G/B together
// per pixel and so CANNOT be expressed as an independent per-channel LUT -
// see gamma/color_filter_backend.h for how Reading mode's grayscale works.)
inline GammaRamp buildInvertedGammaRamp(int kelvin, float brightness) {
    brightness = clampf(brightness, 0.0f, 1.0f);
    const RGBFactors base = kelvinToRGBFactors(kelvin);
    const RGBFactors f = applyBrightness(base, brightness);

    GammaRamp ramp;
    for (int i = 0; i < 256; ++i) {
        const float v = static_cast<float>(255 - i) / 255.0f; // descending
        ramp.red[i]   = static_cast<uint16_t>(clampf(v * 65535.0f * f.r, 0.0f, 65535.0f));
        ramp.green[i] = static_cast<uint16_t>(clampf(v * 65535.0f * f.g, 0.0f, 65535.0f));
        ramp.blue[i]  = static_cast<uint16_t>(clampf(v * 65535.0f * f.b, 0.0f, 65535.0f));
    }
    return ramp;
}

} // namespace careueyes
