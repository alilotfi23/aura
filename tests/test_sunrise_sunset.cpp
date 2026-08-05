#include "thirdparty/catch.hpp"
#include "scheduler/sunrise_sunset.h"

using namespace careueyes;

TEST_CASE("Equator has roughly 12-hour days year round", "[sunrise_sunset]") {
    for (int day : {1, 80, 172, 265, 355}) {
        SunTimes t = calculateSunTimes(0.0, 0.0, day);
        REQUIRE(t.sunriseMinutesUtc.has_value());
        REQUIRE(t.sunsetMinutesUtc.has_value());
        double dayLength = *t.sunsetMinutesUtc - *t.sunriseMinutesUtc;
        REQUIRE(dayLength == Approx(720.0).margin(15.0)); // ~12h +/- 15min
    }
}

TEST_CASE("Sunset is after sunrise", "[sunrise_sunset]") {
    SunTimes t = calculateSunTimes(40.7128, -74.0060, 172); // NYC, summer solstice-ish
    REQUIRE(t.sunriseMinutesUtc.has_value());
    REQUIRE(t.sunsetMinutesUtc.has_value());
    REQUIRE(*t.sunsetMinutesUtc > *t.sunriseMinutesUtc);
}

TEST_CASE("Northern hemisphere summer days are longer than winter days", "[sunrise_sunset]") {
    const double lat = 51.5074; // London
    const double lon = -0.1278;

    SunTimes summer = calculateSunTimes(lat, lon, 172); // ~June 21
    SunTimes winter = calculateSunTimes(lat, lon, 355); // ~Dec 21

    REQUIRE(summer.sunriseMinutesUtc.has_value());
    REQUIRE(winter.sunriseMinutesUtc.has_value());

    double summerLength = *summer.sunsetMinutesUtc - *summer.sunriseMinutesUtc;
    double winterLength = *winter.sunsetMinutesUtc - *winter.sunriseMinutesUtc;

    REQUIRE(summerLength > winterLength);
}

TEST_CASE("Arctic circle experiences polar day in high summer", "[sunrise_sunset]") {
    // Deep inside the Arctic Circle, near summer solstice: sun never sets.
    SunTimes t = calculateSunTimes(78.0, 15.0, 172); // Svalbard-ish, day 172
    REQUIRE_FALSE(t.sunriseMinutesUtc.has_value());
    REQUIRE_FALSE(t.sunsetMinutesUtc.has_value());
}

TEST_CASE("minutesUtcToLocalHM wraps correctly across midnight", "[sunrise_sunset]") {
    // 23:50 UTC + 5 hour offset should wrap to 04:50 the next day.
    HM hm = minutesUtcToLocalHM(23 * 60 + 50, 5.0);
    REQUIRE(hm.hour == 4);
    REQUIRE(hm.minute == 50);
}

TEST_CASE("minutesUtcToLocalHM handles negative offsets", "[sunrise_sunset]") {
    // 01:00 UTC - 5 hours should wrap back to 20:00 previous day.
    HM hm = minutesUtcToLocalHM(60, -5.0);
    REQUIRE(hm.hour == 20);
    REQUIRE(hm.minute == 0);
}

TEST_CASE("minutesUtcToLocalHM with zero offset is identity", "[sunrise_sunset]") {
    HM hm = minutesUtcToLocalHM(6 * 60 + 30, 0.0);
    REQUIRE(hm.hour == 6);
    REQUIRE(hm.minute == 30);
}
