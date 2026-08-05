#pragma once
//
// sunrise_sunset.h
//
// Computes local sunrise/sunset time (in minutes-since-midnight, UTC) for a
// given latitude/longitude and day-of-year, using the standard NOAA solar
// calculation (simplified, non-atmospheric-refraction-corrected form -
// accurate to within ~1-2 minutes for this app's purposes).
//
// Reference: https://gml.noaa.gov/grad/solcalc/solareqns.PDF
//
#include <cmath>
#include <optional>

namespace careueyes {

struct SunTimes {
    // Minutes since UTC midnight. May be absent for polar day/night.
    std::optional<double> sunriseMinutesUtc;
    std::optional<double> sunsetMinutesUtc;
};

namespace detail {
    constexpr double kPi = 3.14159265358979323846;
    inline double deg2rad(double d) { return d * kPi / 180.0; }
    inline double rad2deg(double r) { return r * 180.0 / kPi; }
}

// latitude/longitude in degrees (longitude: negative = West).
// dayOfYear: 1-365(6).
inline SunTimes calculateSunTimes(double latitude, double longitude, int dayOfYear) {
    using namespace detail;

    SunTimes result;

    // Fractional year (gamma), in radians.
    const double gamma = 2.0 * kPi / 365.0 * (dayOfYear - 1);

    // Equation of time (minutes) and solar declination (radians).
    const double eqTime = 229.18 * (0.000075
        + 0.001868 * std::cos(gamma)
        - 0.032077 * std::sin(gamma)
        - 0.014615 * std::cos(2 * gamma)
        - 0.040849 * std::sin(2 * gamma));

    const double decl = 0.006918
        - 0.399912 * std::cos(gamma)
        + 0.070257 * std::sin(gamma)
        - 0.006758 * std::cos(2 * gamma)
        + 0.000907 * std::sin(2 * gamma)
        - 0.002697 * std::cos(3 * gamma)
        + 0.00148  * std::sin(3 * gamma);

    const double latRad = deg2rad(latitude);

    // Hour angle for standard sunrise/sunset (zenith = 90.833 deg, accounts
    // for atmospheric refraction + solar disk radius).
    const double zenith = deg2rad(90.833);
    const double cosH = (std::cos(zenith) / (std::cos(latRad) * std::cos(decl)))
                       - std::tan(latRad) * std::tan(decl);

    if (cosH > 1.0) {
        // Sun never rises (polar night).
        return result;
    }
    if (cosH < -1.0) {
        // Sun never sets (polar day).
        return result;
    }

    const double haDeg = rad2deg(std::acos(cosH)); // hour angle, degrees

    // Solar noon in minutes since UTC midnight.
    const double solarNoon = 720.0 - 4.0 * longitude - eqTime;

    result.sunriseMinutesUtc = solarNoon - 4.0 * haDeg;
    result.sunsetMinutesUtc  = solarNoon + 4.0 * haDeg;

    return result;
}

// Convenience: wraps a UTC-minutes value to a local-time "HH:MM" style pair
// after applying a fixed UTC offset in hours (does not handle DST; caller's
// responsibility if they want DST-aware local time).
struct HM { int hour; int minute; };

inline HM minutesUtcToLocalHM(double minutesUtc, double utcOffsetHours) {
    double local = minutesUtc + utcOffsetHours * 60.0;
    // wrap into [0, 1440)
    local = std::fmod(local, 1440.0);
    if (local < 0) local += 1440.0;
    int h = static_cast<int>(local) / 60;
    int m = static_cast<int>(local) % 60;
    return HM{h, m};
}

} // namespace careueyes
