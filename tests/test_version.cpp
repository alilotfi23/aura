#include "thirdparty/catch.hpp"
#include "version.h"
#include <cstring>

// This mostly exists to catch build-system regressions: if CMake's
// configure_file() step stops running, or the release workflow's
// @semantic-release/exec step writes a malformed VERSION line into
// CMakeLists.txt, this test fails loudly instead of only showing up as a
// blank/garbled version string at runtime.

TEST_CASE("AURA_VERSION is a non-empty, semver-shaped string", "[version]") {
    REQUIRE(std::strlen(AURA_VERSION) > 0);

    // Expect at least two dots (major.minor.patch), without parsing a full
    // semver grammar - just enough to catch "the substitution didn't run"
    // (which would leave the literal text "@PROJECT_VERSION@").
    std::string v = AURA_VERSION;
    REQUIRE(v.find('@') == std::string::npos);
    int dots = 0;
    for (char c : v) if (c == '.') ++dots;
    REQUIRE(dots >= 2);
}

TEST_CASE("AURA_VERSION_MAJOR/MINOR/PATCH are non-negative integers", "[version]") {
    REQUIRE(AURA_VERSION_MAJOR >= 0);
    REQUIRE(AURA_VERSION_MINOR >= 0);
    REQUIRE(AURA_VERSION_PATCH >= 0);
}
