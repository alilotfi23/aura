// gamma_null.cpp
//
// No-op backend used when no native gamma API is available at build/run
// time: e.g. a Linux build without X11 dev libraries, or (in the future)
// a native Wayland session with a compositor lacking wlr-gamma-control.
// Keeps the app usable (schedule logic, previews, etc. still work) even
// when actually changing the screen isn't possible.
//
// Compiled only when neither _WIN32 nor (linux && CAREUEYES_USE_X11) apply.
#if !defined(_WIN32) && !(defined(__linux__) && defined(CAREUEYES_USE_X11))

#include "gamma_backend.h"
#include <iostream>

namespace careueyes {

namespace {

class NullGammaBackend : public IGammaBackend {
public:
    std::vector<MonitorInfo> enumerateMonitors() override {
        return { MonitorInfo{"null-0", "No gamma backend available on this platform"} };
    }

    bool applyRamp(const std::string&, const GammaRamp&) override {
        std::cerr << "[gamma_null] No gamma backend available; ramp not applied.\n";
        return false;
    }
};

} // namespace

std::unique_ptr<IGammaBackend> createGammaBackend() {
    return std::make_unique<NullGammaBackend>();
}

} // namespace careueyes

#endif
