// gamma_x11.cpp
//
// Linux/X11 backend: uses the XRandR extension's per-CRTC gamma ramp API.
// This works under Xorg and XWayland-backed setups that still expose
// XRandR CRTCs, but NOT under native Wayland compositors (see README).
//
// Only compiled when building on Linux with X11 support (see CMakeLists.txt).
#if defined(__linux__) && defined(CAREUEYES_USE_X11)

#include "gamma_backend.h"
#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include <sstream>

namespace careueyes {

namespace {

class X11GammaBackend : public IGammaBackend {
public:
    X11GammaBackend() {
        display_ = XOpenDisplay(nullptr);
    }

    ~X11GammaBackend() override {
        if (display_) XCloseDisplay(display_);
    }

    std::vector<MonitorInfo> enumerateMonitors() override {
        std::vector<MonitorInfo> result;
        if (!display_) return result;

        Window root = DefaultRootWindow(display_);
        XRRScreenResources* res = XRRGetScreenResources(display_, root);
        if (!res) return result;

        for (int i = 0; i < res->ncrtc; ++i) {
            RRCrtc crtc = res->crtcs[i];
            XRRCrtcInfo* info = XRRGetCrtcInfo(display_, res, crtc);
            if (info && info->noutput > 0) {
                MonitorInfo m;
                std::ostringstream oss;
                oss << crtc;
                m.id = oss.str();
                m.name = "CRTC " + m.id;
                result.push_back(m);
            }
            if (info) XRRFreeCrtcInfo(info);
        }
        XRRFreeScreenResources(res);
        return result;
    }

    bool applyRamp(const std::string& monitorId, const GammaRamp& ramp) override {
        if (!display_) return false;

        RRCrtc crtc = static_cast<RRCrtc>(std::stoul(monitorId));
        int size = XRRGetCrtcGammaSize(display_, crtc);
        if (size <= 0) return false;

        XRRCrtcGamma* gamma = XRRAllocGamma(size);
        if (!gamma) return false;

        // Resample our fixed 256-entry ramp to the CRTC's native gamma
        // table size (commonly 256, but not guaranteed).
        for (int i = 0; i < size; ++i) {
            double t = (size == 1) ? 0.0 : static_cast<double>(i) / (size - 1);
            int srcIdx = static_cast<int>(t * 255.0 + 0.5);
            gamma->red[i]   = ramp.red[srcIdx];
            gamma->green[i] = ramp.green[srcIdx];
            gamma->blue[i]  = ramp.blue[srcIdx];
        }

        XRRSetCrtcGamma(display_, crtc, gamma);
        XRRFreeGamma(gamma);
        XFlush(display_);
        return true;
    }

private:
    Display* display_ = nullptr;
};

} // namespace

std::unique_ptr<IGammaBackend> createGammaBackend() {
    return std::make_unique<X11GammaBackend>();
}

} // namespace careueyes

#endif // __linux__ && CAREUEYES_USE_X11
