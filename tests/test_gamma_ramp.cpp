#include "thirdparty/catch.hpp"
#include "core/gamma_ramp.h"

using namespace careueyes;

TEST_CASE("identityRamp is monotonically increasing and spans full range", "[gamma_ramp]") {
    GammaRamp ramp = identityRamp();
    REQUIRE(ramp.red[0] == 0);
    REQUIRE(ramp.green[0] == 0);
    REQUIRE(ramp.blue[0] == 0);
    REQUIRE(ramp.red[255] == 255 * 257);

    for (int i = 1; i < 256; ++i) {
        REQUIRE(ramp.red[i] > ramp.red[i - 1]);
        REQUIRE(ramp.green[i] > ramp.green[i - 1]);
        REQUIRE(ramp.blue[i] > ramp.blue[i - 1]);
    }
}

TEST_CASE("buildGammaRamp at 6500K/100% is close to identity", "[gamma_ramp]") {
    GammaRamp ramp = buildGammaRamp(6500, 1.0f);
    GammaRamp identity = identityRamp();

    // Allow small tolerance since 6500K isn't mathematically exact unity.
    for (int i = 0; i < 256; i += 32) {
        REQUIRE(std::abs(static_cast<int>(ramp.red[i]) - static_cast<int>(identity.red[i])) < 2000);
    }
}

TEST_CASE("buildGammaRamp reduces blue channel for warm temperatures", "[gamma_ramp]") {
    GammaRamp warm = buildGammaRamp(2700, 1.0f);
    GammaRamp identity = identityRamp();

    REQUIRE(warm.blue[255] < identity.blue[255]);
    REQUIRE(warm.red[255] == identity.red[255]); // red stays full below 6600K
}

TEST_CASE("buildGammaRamp scales down with reduced brightness", "[gamma_ramp]") {
    GammaRamp full = buildGammaRamp(6500, 1.0f);
    GammaRamp half = buildGammaRamp(6500, 0.5f);

    REQUIRE(half.red[255] < full.red[255]);
    REQUIRE(half.green[255] < full.green[255]);
    REQUIRE(half.blue[255] < full.blue[255]);
    REQUIRE(half.red[255] == Approx(full.red[255] / 2).margin(300));
}

TEST_CASE("buildGammaRamp clamps brightness outside [0,1]", "[gamma_ramp]") {
    GammaRamp negative = buildGammaRamp(6500, -1.0f);
    GammaRamp zero = buildGammaRamp(6500, 0.0f);
    for (int i = 0; i < 256; ++i) {
        REQUIRE(negative.red[i] == zero.red[i]);
    }

    GammaRamp overOne = buildGammaRamp(6500, 5.0f);
    GammaRamp one = buildGammaRamp(6500, 1.0f);
    for (int i = 0; i < 256; ++i) {
        REQUIRE(overOne.red[i] == one.red[i]);
    }
}

TEST_CASE("buildGammaRamp ramp is monotonically non-decreasing per channel", "[gamma_ramp]") {
    GammaRamp ramp = buildGammaRamp(3400, 0.8f);
    for (int i = 1; i < 256; ++i) {
        REQUIRE(ramp.red[i] >= ramp.red[i - 1]);
        REQUIRE(ramp.green[i] >= ramp.green[i - 1]);
        REQUIRE(ramp.blue[i] >= ramp.blue[i - 1]);
    }
}

TEST_CASE("buildInvertedGammaRamp is monotonically non-increasing per channel", "[gamma_ramp][invert]") {
    GammaRamp ramp = buildInvertedGammaRamp(6500, 0.85f);
    for (int i = 1; i < 256; ++i) {
        REQUIRE(ramp.red[i] <= ramp.red[i - 1]);
        REQUIRE(ramp.green[i] <= ramp.green[i - 1]);
        REQUIRE(ramp.blue[i] <= ramp.blue[i - 1]);
    }
}

TEST_CASE("buildInvertedGammaRamp at input 0 is bright, at input 255 is dark", "[gamma_ramp][invert]") {
    // This is the actual "white background becomes black" effect: what
    // used to map to a low output value (dark) now maps to a high one
    // (bright), and vice versa.
    GammaRamp ramp = buildInvertedGammaRamp(6500, 1.0f);
    REQUIRE(ramp.red[0] > ramp.red[255]);
    REQUIRE(ramp.green[0] > ramp.green[255]);
    REQUIRE(ramp.blue[0] > ramp.blue[255]);
    // Full brightness inverted ramp should hit (near) max at input 0.
    REQUIRE(ramp.red[0] > 60000);
}

TEST_CASE("buildInvertedGammaRamp respects brightness scaling like the normal ramp", "[gamma_ramp][invert]") {
    GammaRamp full = buildInvertedGammaRamp(6500, 1.0f);
    GammaRamp half = buildInvertedGammaRamp(6500, 0.5f);
    REQUIRE(half.red[0] < full.red[0]);
    REQUIRE(half.red[0] == Approx(full.red[0] / 2).margin(300));
}

TEST_CASE("buildInvertedGammaRamp is the mirror image of buildGammaRamp", "[gamma_ramp][invert]") {
    GammaRamp normal = buildGammaRamp(5500, 0.9f);
    GammaRamp inverted = buildInvertedGammaRamp(5500, 0.9f);
    for (int i = 0; i < 256; ++i) {
        REQUIRE(inverted.red[i] == normal.red[255 - i]);
        REQUIRE(inverted.green[i] == normal.green[255 - i]);
        REQUIRE(inverted.blue[i] == normal.blue[255 - i]);
    }
}
