// color_filter_null.cpp
//
// Fallback for platforms without a grayscale implementation - currently
// Linux (see color_filter_backend.h for why: no standard cross-desktop
// API exists the way Windows' Magnification API provides one).
//
// Compiled whenever _WIN32 is not defined.
#ifndef _WIN32

#include "color_filter_backend.h"
#include <iostream>

namespace careueyes {

namespace {

class NullColorFilterBackend : public IColorFilterBackend {
public:
    bool isSupported() const override { return false; }

    bool setGrayscale(bool) override {
        std::cerr << "[color_filter_null] Grayscale (Reading mode) is not "
                     "implemented on this platform yet - no standard "
                     "cross-desktop color-filter API exists on Linux. "
                     "Temperature/brightness still apply normally.\n";
        return false;
    }
};

} // namespace

std::unique_ptr<IColorFilterBackend> createColorFilterBackend() {
    return std::make_unique<NullColorFilterBackend>();
}

} // namespace careueyes

#endif // !_WIN32
