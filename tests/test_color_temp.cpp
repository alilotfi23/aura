#include "thirdparty/catch.hpp"
#include "core/color_temp.h"

using namespace careueyes;

TEST_CASE("6500K (daylight neutral) is approximately unity on all channels", "[color_temp]") {
    RGBFactors f = kelvinToRGBFactors(6500);
    REQUIRE(f.r == Approx(1.0f).margin(0.02));
    REQUIRE(f.g == Approx(1.0f).margin(0.02));
    REQUIRE(f.b == Approx(1.0f).margin(0.02));
}

TEST_CASE("Warm temperatures (below 6600K) keep red at full strength", "[color_temp]") {
    for (int k : {1000, 2000, 3400, 5000, 6500}) {
        RGBFactors f = kelvinToRGBFactors(k);
        REQUIRE(f.r == Approx(1.0f).margin(1e-4));
    }
}

TEST_CASE("Blue factor decreases as temperature drops (warmer)", "[color_temp]") {
    RGBFactors coolF = kelvinToRGBFactors(6500);
    RGBFactors warmF = kelvinToRGBFactors(3400);
    RGBFactors veryWarmF = kelvinToRGBFactors(1900);

    REQUIRE(warmF.b < coolF.b);
    REQUIRE(veryWarmF.b < warmF.b);
}

TEST_CASE("Blue factor is zero at or below 1900K", "[color_temp]") {
    RGBFactors f = kelvinToRGBFactors(1900);
    REQUIRE(f.b == Approx(0.0f).margin(1e-4));
}

TEST_CASE("Green factor increases toward 1.0 as temperature rises", "[color_temp]") {
    RGBFactors low = kelvinToRGBFactors(2000);
    RGBFactors mid = kelvinToRGBFactors(6500);
    REQUIRE(low.g < mid.g);
}

TEST_CASE("All factors stay within [0,1] across the full supported range", "[color_temp]") {
    for (int k = 1000; k <= 25000; k += 250) {
        RGBFactors f = kelvinToRGBFactors(k);
        REQUIRE(f.r >= 0.0f); REQUIRE(f.r <= 1.0f);
        REQUIRE(f.g >= 0.0f); REQUIRE(f.g <= 1.0f);
        REQUIRE(f.b >= 0.0f); REQUIRE(f.b <= 1.0f);
    }
}

TEST_CASE("Out-of-range Kelvin values are clamped rather than producing garbage", "[color_temp]") {
    RGBFactors low = kelvinToRGBFactors(-500);
    RGBFactors clampedLow = kelvinToRGBFactors(1000);
    REQUIRE(low.r == Approx(clampedLow.r));
    REQUIRE(low.g == Approx(clampedLow.g));
    REQUIRE(low.b == Approx(clampedLow.b));

    RGBFactors high = kelvinToRGBFactors(999999);
    RGBFactors clampedHigh = kelvinToRGBFactors(25000);
    REQUIRE(high.r == Approx(clampedHigh.r));
    REQUIRE(high.g == Approx(clampedHigh.g));
    REQUIRE(high.b == Approx(clampedHigh.b));
}

TEST_CASE("applyBrightness scales all channels linearly", "[color_temp]") {
    RGBFactors base{0.8f, 0.6f, 0.4f};
    RGBFactors scaled = applyBrightness(base, 0.5f);
    REQUIRE(scaled.r == Approx(0.4f));
    REQUIRE(scaled.g == Approx(0.3f));
    REQUIRE(scaled.b == Approx(0.2f));
}

TEST_CASE("applyBrightness at 1.0 is a no-op", "[color_temp]") {
    RGBFactors base{0.8f, 0.6f, 0.4f};
    RGBFactors scaled = applyBrightness(base, 1.0f);
    REQUIRE(scaled.r == Approx(base.r));
    REQUIRE(scaled.g == Approx(base.g));
    REQUIRE(scaled.b == Approx(base.b));
}
