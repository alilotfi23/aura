// color_filter_windows.cpp
//
// Implements grayscale (Reading mode) via the Windows Magnification API's
// MagSetFullscreenColorEffect(), which applies a 5x5 color matrix to the
// whole desktop. This is the same documented mechanism behind Windows'
// own Settings > Ease of Access > Color Filters > Grayscale toggle.
//
// NOTE (read this before debugging a rendering issue): this file compiles
// under MSVC (checked via CI) but its actual on-screen behavior has not
// been visually verified on a real Windows machine - there was none
// available while writing it. If grayscale doesn't visually apply, check
// first whether MagInitialize() succeeded (it can fail if another
// magnifier/accessibility tool already owns the effect, or if running
// over Remote Desktop) and whether the color matrix math below needs
// adjusting for your Windows version.
//
#ifdef _WIN32

#include "color_filter_backend.h"
#include "../core/color_temp.h"
#include <windows.h>
#include <magnification.h>

#pragma comment(lib, "Magnification.lib")

namespace careueyes {

namespace {

class WindowsColorFilterBackend : public IColorFilterBackend {
public:
    WindowsColorFilterBackend() {
        initialized_ = MagInitialize() != FALSE;
    }

    ~WindowsColorFilterBackend() override {
        if (initialized_) {
            // Restore identity before uninitializing so the desktop isn't
            // left grayscale if the app exits while a preset is active.
            setGrayscale(false);
            MagUninitialize();
        }
    }

    bool isSupported() const override {
        return initialized_;
    }

    bool setGrayscale(bool grayscale) override {
        return applyDisplayEffect(6500, 1.0f, false, grayscale);
    }

    bool applyDisplayEffect(int kelvin, float brightness, bool invert, bool grayscale) override {
        if (!initialized_) return false;
        const auto factors = applyBrightness(
            grayscale || kelvin == 6500 ? RGBFactors{} : kelvinToRGBFactors(kelvin),
            clampf(brightness, 0.0f, 1.0f));
        const float channels[] = {factors.r, factors.g, factors.b};
        const float luma[] = {0.30f, 0.59f, 0.11f};
        MAGCOLOREFFECT effect{};
        for (int input = 0; input < 3; ++input) {
            for (int output = 0; output < 3; ++output) {
                const float weight = grayscale ? luma[input] : (input == output ? 1.0f : 0.0f);
                effect.transform[input][output] = weight * channels[output] * (invert ? -1.0f : 1.0f);
            }
        }
        for (int output = 0; output < 3; ++output)
            effect.transform[4][output] = invert ? channels[output] : 0.0f;
        effect.transform[3][3] = 1.0f;
        effect.transform[4][4] = 1.0f;
        return MagSetFullscreenColorEffect(&effect) != FALSE;
    }

private:
    bool initialized_ = false;
};

} // namespace

std::unique_ptr<IColorFilterBackend> createColorFilterBackend() {
    return std::make_unique<WindowsColorFilterBackend>();
}

} // namespace careueyes

#endif // _WIN32
