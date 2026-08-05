// gamma_windows.cpp
//
// Windows backend: uses GDI's SetDeviceGammaRamp, per-monitor, via
// EnumDisplayMonitors + CreateDC on each monitor's device name.
//
// Only compiled when building on Windows (see CMakeLists.txt).
#ifdef _WIN32

#include "gamma_backend.h"
#include <windows.h>
#include <vector>

namespace careueyes {

namespace {

struct MonitorEnumCtx {
    std::vector<MonitorInfo> monitors;
};

BOOL CALLBACK enumProc(HMONITOR hMon, HDC, LPRECT, LPARAM lParam) {
    auto* ctx = reinterpret_cast<MonitorEnumCtx*>(lParam);
    MONITORINFOEXA info;
    info.cbSize = sizeof(info);
    if (GetMonitorInfoA(hMon, &info)) {
        MonitorInfo m;
        m.id = info.szDevice;
        m.name = info.szDevice;
        ctx->monitors.push_back(m);
    }
    return TRUE;
}

class WindowsGammaBackend : public IGammaBackend {
public:
    std::vector<MonitorInfo> enumerateMonitors() override {
        MonitorEnumCtx ctx;
        EnumDisplayMonitors(nullptr, nullptr, enumProc, reinterpret_cast<LPARAM>(&ctx));
        return ctx.monitors;
    }

    bool applyRamp(const std::string& monitorId, const GammaRamp& ramp) override {
        HDC hdc = CreateDCA(monitorId.c_str(), monitorId.c_str(), nullptr, nullptr);
        if (!hdc) return false;

        struct WinGammaRamp {
            WORD red[256];
            WORD green[256];
            WORD blue[256];
        } winRamp;

        for (int i = 0; i < 256; ++i) {
            winRamp.red[i]   = ramp.red[i];
            winRamp.green[i] = ramp.green[i];
            winRamp.blue[i]  = ramp.blue[i];
        }

        BOOL ok = SetDeviceGammaRamp(hdc, &winRamp);
        DeleteDC(hdc);
        return ok != FALSE;
    }
};

} // namespace

std::unique_ptr<IGammaBackend> createGammaBackend() {
    return std::make_unique<WindowsGammaBackend>();
}

} // namespace careueyes

#endif // _WIN32
