// main.cpp
//
// Minimal CLI front-end so the project builds and runs end-to-end without
// a GUI toolkit dependency yet. Swap this for a Qt (or other) UI later --
// the core/ and gamma/ modules are already UI-agnostic.
//
// Usage:
//   careueyes --temp 3400 --brightness 80
//   careueyes --reset
//   careueyes --sun-times --lat 40.71 --lon -74.01
//
#include <iostream>
#include <string>
#include <cstring>
#include <ctime>

#include "core/color_temp.h"
#include "core/gamma_ramp.h"
#include "scheduler/sunrise_sunset.h"
#include "gamma/gamma_backend.h"
#include "version.h"

namespace {

void printUsage() {
    std::cout <<
        "aura - eye-care color temperature utility\n"
        "\n"
        "  --temp <K>            Set color temperature in Kelvin (1000-25000)\n"
        "  --brightness <0-100>  Set brightness percent (default 100)\n"
        "  --reset                Restore normal display (identity gamma ramp)\n"
        "  --list-monitors        List detected monitors\n"
        "  --sun-times --lat <deg> --lon <deg>   Print today's sunrise/sunset (UTC)\n"
        "  --version, -v          Print version and exit\n";
}

int dayOfYearUtcNow() {
    std::time_t t = std::time(nullptr);
    std::tm utc{};
#if defined(_WIN32)
    gmtime_s(&utc, &t);
#else
    gmtime_r(&t, &utc);
#endif
    return utc.tm_yday + 1;
}

} // namespace

int main(int argc, char** argv) {
    int kelvin = -1;
    int brightnessPct = 100;
    bool doReset = false;
    bool listMonitors = false;
    bool sunTimes = false;
    double lat = 0.0, lon = 0.0;
    bool haveLat = false, haveLon = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        auto nextVal = [&](const char* flag) -> std::string {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for " << flag << "\n";
                std::exit(1);
            }
            return argv[++i];
        };

        if (arg == "--temp") kelvin = std::stoi(nextVal("--temp"));
        else if (arg == "--brightness") brightnessPct = std::stoi(nextVal("--brightness"));
        else if (arg == "--reset") doReset = true;
        else if (arg == "--list-monitors") listMonitors = true;
        else if (arg == "--sun-times") sunTimes = true;
        else if (arg == "--lat") { lat = std::stod(nextVal("--lat")); haveLat = true; }
        else if (arg == "--lon") { lon = std::stod(nextVal("--lon")); haveLon = true; }
        else if (arg == "--help" || arg == "-h") { printUsage(); return 0; }
        else if (arg == "--version" || arg == "-v") {
            std::cout << "aura " << AURA_VERSION << "\n";
            return 0;
        }
        else {
            std::cerr << "Unknown argument: " << arg << "\n";
            printUsage();
            return 1;
        }
    }

    if (sunTimes) {
        if (!haveLat || !haveLon) {
            std::cerr << "--sun-times requires --lat and --lon\n";
            return 1;
        }
        auto times = careueyes::calculateSunTimes(lat, lon, dayOfYearUtcNow());
        if (times.sunriseMinutesUtc && times.sunsetMinutesUtc) {
            auto sr = careueyes::minutesUtcToLocalHM(*times.sunriseMinutesUtc, 0.0);
            auto ss = careueyes::minutesUtcToLocalHM(*times.sunsetMinutesUtc, 0.0);
            std::printf("Sunrise (UTC): %02d:%02d\n", sr.hour, sr.minute);
            std::printf("Sunset  (UTC): %02d:%02d\n", ss.hour, ss.minute);
        } else {
            std::cout << "No sunrise/sunset today at this latitude (polar day/night).\n";
        }
        return 0;
    }

    auto backend = careueyes::createGammaBackend();

    if (listMonitors) {
        for (const auto& m : backend->enumerateMonitors()) {
            std::cout << m.id << "  (" << m.name << ")\n";
        }
        return 0;
    }

    if (doReset) {
        bool ok = backend->resetAll();
        std::cout << (ok ? "Display reset to normal.\n" : "Failed to reset display.\n");
        return ok ? 0 : 1;
    }

    if (kelvin < 0) {
        printUsage();
        return 1;
    }

    float brightness = static_cast<float>(brightnessPct) / 100.0f;
    auto ramp = careueyes::buildGammaRamp(kelvin, brightness);
    bool ok = backend->applyRampAll(ramp);
    std::cout << (ok ? "Applied " : "Failed to apply ")
              << kelvin << "K at " << brightnessPct << "% brightness.\n";
    return ok ? 0 : 1;
}
