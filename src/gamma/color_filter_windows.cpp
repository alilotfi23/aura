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
        if (!initialized_) return false;

        MAGCOLOREFFECT effect;
        if (grayscale) {
            // Standard NTSC luma weights, applied to all three output
            // channels so R=G=B=luma per pixel - a true desaturation,
            // which (unlike a gamma ramp) this API can do because it
            // sees all three input channels at once.
            MAGCOLOREFFECT gray = {
                0.30f, 0.30f, 0.30f, 0.0f, 0.0f,
                0.59f, 0.59f, 0.59f, 0.0f, 0.0f,
                0.11f, 0.11f, 0.11f, 0.0f, 0.0f,
                0.00f, 0.00f, 0.00f, 1.0f, 0.0f,
                0.00f, 0.00f, 0.00f, 0.0f, 1.0f,
            };
            effect = gray;
        } else {
            MAGCOLOREFFECT identity = {
                1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
                0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
                0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
            };
            effect = identity;
        }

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
