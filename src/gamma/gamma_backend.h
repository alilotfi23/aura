#pragma once
//
// gamma_backend.h
//
// Platform-agnostic interface for applying a gamma ramp to one or more
// displays. Concrete implementations live in gamma_windows.cpp (GDI) and
// gamma_x11.cpp (XRandR). A Wayland backend is intentionally out of scope
// here (see README) since there is no universal protocol for it.
//
#include <string>
#include <vector>
#include <memory>
#include "../core/gamma_ramp.h"

namespace careueyes {

struct MonitorInfo {
    std::string id;     // platform-specific identifier
    std::string name;   // human-readable name
};

class IGammaBackend {
public:
    virtual ~IGammaBackend() = default;

    // Enumerate available monitors.
    virtual std::vector<MonitorInfo> enumerateMonitors() = 0;

    // Apply a ramp to a specific monitor (by id from enumerateMonitors).
    virtual bool applyRamp(const std::string& monitorId, const GammaRamp& ramp) = 0;

    // Apply the same ramp to all monitors. Default impl loops over
    // enumerateMonitors(); backends may override for efficiency.
    virtual bool applyRampAll(const GammaRamp& ramp) {
        const auto monitors = enumerateMonitors();
        bool ok = !monitors.empty();
        for (const auto& m : monitors) {
            ok = applyRamp(m.id, ramp) && ok;
        }
        return ok;
    }

    // Restore identity ramp (normal display) on all monitors.
    virtual bool resetAll() {
        return applyRampAll(identityRamp());
    }
};

// Factory - implemented once per platform translation unit, selected by
// CMake based on target OS.
std::unique_ptr<IGammaBackend> createGammaBackend();

} // namespace careueyes
