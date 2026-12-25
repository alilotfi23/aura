#pragma once
//
// color_filter_backend.h
//
// Some display effects can't be expressed as a per-channel gamma ramp
// because they need to blend R/G/B together per pixel (a gamma ramp is an
// independent 1D lookup table per channel - it can transform "how bright is
// red" but it can never compute "0.3*R + 0.59*G + 0.11*B" because it never
// sees more than one channel's value at a time).
//
// Grayscale/desaturation (used by the "Reading" preset, for an E-ink look)
// is exactly this kind of effect, so it needs a different OS mechanism:
//
//   Windows: the Magnification API's MagSetFullscreenColorEffect() applies
//   a system-wide 5x5 color transform matrix to the whole desktop. This is
//   the same public, documented mechanism Windows' own Settings > Ease of
//   Access > Color Filters feature is built on - not a private hack.
//   Reference: https://learn.microsoft.com/windows/win32/api/magnification/nf-magnification-magsetfullscreencoloreffect
//
//   Linux: there is no equivalent standard, cross-desktop API. GNOME/KDE
//   each have their own accessibility color-filter toggles (gsettings /
//   kwin scripting respectively), and a from-scratch implementation would
//   mean a real-time compositor shader (e.g. a picom/KWin effect), which is
//   desktop-environment-specific in the same way Wayland gamma is (see
//   README). Not implemented here - the null backend below reports
//   "unsupported" rather than silently doing nothing.
//
// IMPORTANT CAVEAT: the Windows implementation in color_filter_windows.cpp
// has been written against Microsoft's documented API surface and compiles
// under MSVC (verified via this project's Windows CI), but has NOT been
// visually verified on a real Windows desktop by the author of this code -
// there was no Windows machine available to test on. Please verify Reading
// mode's grayscale actually renders correctly and report back if not.
//
#include <memory>

namespace careueyes {

class IColorFilterBackend {
public:
    virtual ~IColorFilterBackend() = default;

    // Returns false if this platform/build has no working implementation
    // (the null backend always returns false here).
    virtual bool isSupported() const = 0;

    // Applies (or removes, if grayscale=false) a full-screen grayscale
    // filter. Returns false on failure (including "unsupported").
    virtual bool setGrayscale(bool grayscale) = 0;
    // Apply a complete desktop transform when supported by the platform.
    virtual bool applyDisplayEffect(int, float, bool, bool) { return false; }
};

std::unique_ptr<IColorFilterBackend> createColorFilterBackend();

} // namespace careueyes
