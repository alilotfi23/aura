#pragma once
//
// color_temp.h
//
// Converts a color temperature in Kelvin (1000K-25000K typical range for
// this kind of app is ~1000K-10000K) into RGB multiplier factors in [0,1].
// These factors are then applied to a gamma ramp to make the display look
// "warmer" (more red/less blue) or "cooler" (more blue).
//
// Algorithm: Tanner Helland's polynomial approximation of blackbody
// radiation color, the same approach used by redshift/f.lux-style tools.
//
#include <cmath>
#include <algorithm>

namespace careueyes {

struct RGBFactors {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
};

// Clamp helper (avoid depending on C++17 std::clamp everywhere just in case).
inline float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

// kelvin: color temperature, clamped internally to [1000, 25000].
// Returns per-channel multipliers in [0,1] to apply to a linear gamma ramp.
inline RGBFactors kelvinToRGBFactors(int kelvin) {
    kelvin = std::max(1000, std::min(25000, kelvin));
    if (kelvin == 6500) return RGBFactors{};
    const float temp = kelvin / 100.0f;

    RGBFactors f;

    // Red
    if (temp <= 66.0f) {
        f.r = 1.0f;
    } else {
        f.r = 1.292936186f * std::pow(temp - 60.0f, -0.1332047592f);
        f.r = clampf(f.r, 0.0f, 1.0f);
    }

    // Green
    if (temp <= 66.0f) {
        f.g = 0.39008157876901960784f * std::log(temp) - 0.63184144378862745098f;
    } else {
        f.g = 1.12989086089529411765f * std::pow(temp - 60.0f, -0.0755148492f);
    }
    f.g = clampf(f.g, 0.0f, 1.0f);

    // Blue
    if (temp >= 66.0f) {
        f.b = 1.0f;
    } else if (temp <= 19.0f) {
        f.b = 0.0f;
    } else {
        f.b = 0.54320678911019607843f * std::log(temp - 10.0f) - 1.19625408914f;
        f.b = clampf(f.b, 0.0f, 1.0f);
    }

    return f;
}

// Applies a brightness scale (0.0 - 1.0+, typically 0.1 - 1.0) on top of
// the color-temperature factors. Mirrors the "brightness" slider in the
// screenshot, which is really a gamma-ramp scale, not real backlight control.
inline RGBFactors applyBrightness(const RGBFactors& in, float brightness) {
    RGBFactors out;
    out.r = in.r * brightness;
    out.g = in.g * brightness;
    out.b = in.b * brightness;
    return out;
}

} // namespace careueyes
