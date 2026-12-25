#include "thirdparty/catch.hpp"
#include "presets.h"

using namespace careueyes;

TEST_CASE("Display presets have the reviewed default values", "[presets]") {
    const auto& presets = builtinPresets();
    const int kelvin[] = {6500, 4000, 6500, 6500, 5000, 6500, 4500, 5500};
    const int brightness[] = {100, 75, 90, 80, 80, 100, 65, 80};
    REQUIRE(presets.size() == 8);
    for (size_t i = 0; i < presets.size(); ++i) {
        CHECK(presets[i].kelvin == kelvin[i]);
        CHECK(presets[i].brightnessPct == brightness[i]);
        CHECK(presets[i].invert == (presets[i].name == "Editing"));
        CHECK_FALSE(presets[i].grayscale);
    }
    CHECK(kNightKelvin == 3000);
    CHECK(kNightBrightnessPct == 60);
}
